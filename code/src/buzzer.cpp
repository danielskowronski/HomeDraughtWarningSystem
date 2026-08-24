#include "buzzer.h"

void buzzerInit()
{
  ledcAttach(BUZZER_PIN, BUZZER_FREQ, BUZZER_RESOLUTION);
}

void buzzerOn()
{
  ledcWriteTone(BUZZER_PIN, BUZZER_FREQ);
}

void buzzerOff()
{
  ledcWriteTone(BUZZER_PIN, 0);
}
