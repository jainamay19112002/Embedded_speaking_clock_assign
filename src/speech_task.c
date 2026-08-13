#include <stdio.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "time_msg.h"
#include "speech_tokens.h"

/* Our input line from the NTP task */
extern QueueHandle_t time_queue;

/* 
 * These arrays hold the "vocabulary" of our clock. 
 * Instead of sending raw audio, we send these text tokens over the 
 * serial port. The Python script on the other end knows what 
 * TOK_FOURTEEN means and will use its own voice to say it.
 */
static const char *ones[] = {
    TOK_ZERO, TOK_ONE,     TOK_TWO,       TOK_THREE,
    TOK_FOUR, TOK_FIVE,    TOK_SIX,       TOK_SEVEN,
    TOK_EIGHT,TOK_NINE,    TOK_TEN,       TOK_ELEVEN,
    TOK_TWELVE, TOK_THIRTEEN, TOK_FOURTEEN, TOK_FIFTEEN,
    TOK_SIXTEEN, TOK_SEVENTEEN, TOK_EIGHTEEN, TOK_NINETEEN
};

static const char *tens[] = {
    NULL, NULL,
    TOK_TWENTY, TOK_THIRTY, TOK_FORTY, TOK_FIFTY
};

/* 
 * A little bit of logic to handle numbers like "twenty-five".
 * We break it down into the 'tens' part and the 'ones' part.
 */
static void speak_number(uint8_t n)
{
    if (n < 20)
    {
        /* Simple lookup for 0-19 */
        printf("%s", ones[n]);
    }
    else
    {
        /* For 20-59, we print the tens (e.g., "thirty") 
         * and then the ones (e.g., "two") if it's not a round number.
         */
        printf("%s", tens[n / 10]);
        if (n % 10 != 0)
        {
            printf("%s", ones[n % 10]);
        }
    }
}

/* 
 * This builds the whole "sentence" of tokens. 
 * It follows a strict format that our Python TTS bridge expects:
 * TOKEN <Word>
 * ...
 * END
 */
static void speak_time(uint8_t hour, uint8_t minute, uint8_t second)
{
    printf("[SPEECH] Emitting token stream:\r\n");

    /* "The time is..." */
    printf(TOK_THE);
    printf(TOK_TIME);
    printf(TOK_IS);

    /* "...fourteen hours..." */
    speak_number(hour);
    printf(TOK_HOURS);

    /* "...thirty-two minutes..." */
    speak_number(minute);
    printf(TOK_MINUTES);

    /* "...and..." */
    printf(TOK_AND);

    /* "...five seconds." */
    speak_number(second);
    printf(TOK_SECONDS);

    /* Crucial: tell the host we're done so it can start speaking. */
    printf(TOK_END);
}

/*
 * speech_task
 *
 * This task is the "mouth" of our system. It stays asleep until 
 * a time message arrives in the queue, then it starts yapping 
 * (printing tokens) to the serial console.
 */
void speech_task(void *pvParameters)
{
    (void)pvParameters;

    time_msg msg;

    printf("[SPEECH] Task started. Waiting for time message.\r\n");

    while(1)
    {
        /* 
         * Wait here forever until something shows up in the queue.
         * The queue is great because it decouples the timing of the 
         * network fetch from the timing of the speech output.
         */
        xQueueReceive(time_queue, &msg, portMAX_DELAY);

        printf("[SPEECH] Received time %02d:%02d:%02d — speaking.\r\n",
               msg.hour, msg.minute, msg.second);

        /* Generate the stream of tokens */
        speak_time(msg.hour, msg.minute, msg.second);
    }
}
