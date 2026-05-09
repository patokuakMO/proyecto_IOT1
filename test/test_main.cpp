#include <unity.h>
#include <Arduino.h>

int estado = 0;
const int PIN = D1;

void encenderLED()
{
  digitalWrite(PIN, HIGH);
  estado = 1;
}

void apagarLED()
{
  digitalWrite(PIN, LOW);
  estado = 0;
}

void test_encender_led(void)
{
  encenderLED();
  TEST_ASSERT_EQUAL(1, estado);
}

void test_apagar_led(void)
{
  apagarLED();
  TEST_ASSERT_EQUAL(0, estado);
}

void test_estado_inicial(void)
{
  TEST_ASSERT_EQUAL(0, estado);
}

void setup()
{
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial);
  RUN_TEST(test_encender_led);
  RUN_TEST(test_apagar_led);
  UNITY_END();
}

void loop()
{
}