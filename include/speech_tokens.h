#ifndef SPEECH_TOKENS_H
#define SPEECH_TOKENS_H

/*
 * speech_tokens.h
 *
 * Defines the token strings emitted over UART.
 * The host-side Python TTS bridge reads these and
 * converts them to speech using eSpeak.
 *
 * Protocol:
 *   TOKEN <word>\n   — emit a word
 *   TOKEN <number>\n — emit a number (0–59)
 *   END\n            — end of utterance, trigger speech
 *
 * Example output for 14:32:05 IST:
 *   TOKEN THE
 *   TOKEN TIME
 *   TOKEN IS
 *   TOKEN FOURTEEN
 *   TOKEN HOURS
 *   TOKEN THIRTY
 *   TOKEN TWO
 *   TOKEN MINUTES
 *   TOKEN AND
 *   TOKEN FIVE
 *   TOKEN SECONDS
 *   END
 */

/* Structural words */
#define TOK_THE         "TOKEN THE\n"
#define TOK_TIME        "TOKEN TIME\n"
#define TOK_IS          "TOKEN IS\n"
#define TOK_HOURS       "TOKEN HOURS\n"
#define TOK_MINUTES     "TOKEN MINUTES\n"
#define TOK_AND         "TOKEN AND\n"
#define TOK_SECONDS     "TOKEN SECONDS\n"
#define TOK_END         "END\n"

/* Number words 0–19 */
#define TOK_ZERO        "TOKEN ZERO\n"
#define TOK_ONE         "TOKEN ONE\n"
#define TOK_TWO         "TOKEN TWO\n"
#define TOK_THREE       "TOKEN THREE\n"
#define TOK_FOUR        "TOKEN FOUR\n"
#define TOK_FIVE        "TOKEN FIVE\n"
#define TOK_SIX         "TOKEN SIX\n"
#define TOK_SEVEN       "TOKEN SEVEN\n"
#define TOK_EIGHT       "TOKEN EIGHT\n"
#define TOK_NINE        "TOKEN NINE\n"
#define TOK_TEN         "TOKEN TEN\n"
#define TOK_ELEVEN      "TOKEN ELEVEN\n"
#define TOK_TWELVE      "TOKEN TWELVE\n"
#define TOK_THIRTEEN    "TOKEN THIRTEEN\n"
#define TOK_FOURTEEN    "TOKEN FOURTEEN\n"
#define TOK_FIFTEEN     "TOKEN FIFTEEN\n"
#define TOK_SIXTEEN     "TOKEN SIXTEEN\n"
#define TOK_SEVENTEEN   "TOKEN SEVENTEEN\n"
#define TOK_EIGHTEEN    "TOKEN EIGHTEEN\n"
#define TOK_NINETEEN    "TOKEN NINETEEN\n"

/* Tens words 20–50 */
#define TOK_TWENTY      "TOKEN TWENTY\n"
#define TOK_THIRTY      "TOKEN THIRTY\n"
#define TOK_FORTY       "TOKEN FORTY\n"
#define TOK_FIFTY       "TOKEN FIFTY\n"

#endif /* SPEECH_TOKENS_H */
