#!/usr/bin/env python3
"""
tts_bridge.py
=============
This script acts as the "ears" and "voice" for our embedded clock.
It listens to the serial output from QEMU, parses the speech tokens,
and then uses the computer's built-in text-to-speech to say the time.
"""

import sys
import subprocess
import os

# ------------------------------------------------------------------
# We convert numbers like 32 into "thirty two" so the speech engine
# sounds more natural when it speaks.
# ------------------------------------------------------------------
ONES = [
    "zero", "one", "two", "three", "four", "five", "six", "seven",
    "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
    "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"
]
TENS = ["", "", "twenty", "thirty", "forty", "fifty"]

def number_to_words(n: int) -> str:
    """A helper to turn integers (0-59) into English words."""
    if n < 20:
        return ONES[n]
    elif n % 10 == 0:
        return TENS[n // 10]
    else:
        return TENS[n // 10] + " " + ONES[n % 10]

# ------------------------------------------------------------------
# The firmware sends lines like "TOKEN FOURTEEN". 
# This function strips the "TOKEN " part and cleans it up.
# ------------------------------------------------------------------
def token_to_word(token: str) -> str:
    """
    Takes a token payload and turns it into a speakable word.
    It handles both word tokens (like "HOURS") and numeric tokens.
    """
    token = token.strip().upper()

    # If the token is a number (like "14"), convert it to words
    try:
        n = int(token)
        return number_to_words(n)
    except ValueError:
        pass

    # Otherwise, it's a word like "THE" or "TIME"
    return token.lower()

# ------------------------------------------------------------------
# This is where the magic happens. We try to find a speech engine 
# on the system and tell it to say our sentence.
# ------------------------------------------------------------------
def speak(text: str):
    """Makes the computer actually speak the provided text."""
    print(f"[TTS] Speaking: \"{text}\"", flush=True)

    # We try a few different options for speech engines, 
    # starting with eSpeak and falling back to PowerShell.
    espeak_candidates = [
        r"C:\Program Files\eSpeak NG\espeak-ng.exe",
        r"C:\Program Files (x86)\eSpeak NG\espeak-ng.exe",
        "espeak-ng",
        "espeak",
    ]

    for espeak in espeak_candidates:
        try:
            # -v en-in gives it a nice Indian English accent
            result = subprocess.run(
                [espeak, "-v", "en-in", "-s", "140", text],
                capture_output=True, timeout=10
            )
            if result.returncode == 0:
                return
        except (FileNotFoundError, subprocess.TimeoutExpired):
            continue

    # Fallback: If you're on Windows and don't have eSpeak, 
    # we use this PowerShell trick to get the job done.
    print("[TTS] eSpeak not found — using Windows TTS fallback.", flush=True)
    ps_cmd = (
        f'Add-Type -AssemblyName System.Speech; '
        f'$s = New-Object System.Speech.Synthesis.SpeechSynthesizer; '
        f'$s.Rate = -1; '
        f'$s.Speak("{text}")'
    )
    subprocess.run(
        ["powershell.exe", "-Command", ps_cmd],
        timeout=15
    )

# ------------------------------------------------------------------
# The main listener loop. It reads from stdin, which is piped 
# directly from the QEMU console output.
# ------------------------------------------------------------------
def main():
    print("[TTS] Bridge started. Waiting for token stream...", flush=True)

    words = []

    for raw_line in sys.stdin:
        line = raw_line.strip()

        if not line:
            continue

        # Look for the start of a speech token
        if line.startswith("TOKEN "):
            payload = line[6:]          # grab the word after "TOKEN "
            word = token_to_word(payload)
            words.append(word)
            print(f"[TTS] Token: {payload!r} → word: {word!r}", flush=True)

        # "END" means the firmware has finished the sentence
        elif line == "END":
            if words:
                sentence = " ".join(words)
                print(f"[TTS] Full sentence: {sentence}", flush=True)
                speak(sentence)
                words = []
            else:
                print("[TTS] END received but no tokens accumulated.", flush=True)

        else:
            # If the line isn't a speech token, it's probably 
            # a debug message from the firmware. We print it with [FW].
            print(f"[FW] {line}", flush=True)

if __name__ == "__main__":
    main()
