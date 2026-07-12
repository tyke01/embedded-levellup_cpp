#include <Arduino.h>
#include <esp_heap_caps.h>

// x is a variable(integer) that holds the value 42
int x = 42;

// P is a pointer (*p) that stores the address of x (&x)
int *p = &x;

int g = 7;

void setup() {
  Serial.begin(115200);
  delay(2000);

  // stored in flash (read-only memory)
  const char *text = "hello";

  Serial.println("alive");
  // We are printing the address of x
  Serial.printf("address of x: %p\n", (void *)&x);

  Serial.printf("p holds:  %p\n", (void *)p);
  Serial.printf("address of p: %p\n", (void *)&p);
  Serial.printf("p points to value: %d\n", *p);

  // We are changing the value of x using the pointer p
  // STATEMENT.   The * is an OPERATION: "go to where p points, write 99"
  *p = 99;
  Serial.printf("x is now: %d\n", x);

  Serial.printf("\n");
  Serial.printf("local X: %p\n", (void *)&x);
  Serial.printf("global g: %p\n", (void *)&g);
  // We are printing the address of the string literal "hello"
  // Address rangeWhat it is0x3F40_0000 – 0x3F7F_FFFFFLASH — read-only. Your constants and string literals.0x3FF8_0000 – 0x3FFF_FFFFRAM — writable. Your variables.0x400D_0000 – 0x40BF_FFFFFLASH — your compiled code.
  Serial.printf("the word hello: %p\n", (void *)text);
  Serial.printf("setup() itself: %p\n", (void *)setup);
}

void loop() {}
