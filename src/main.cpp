#include <Arduino.h>

void level1() {
  int marker = 11;
  Serial.printf("level1 marker: %p\n", (void *)&marker);
}
void level3() {
  int marker = 33;
  Serial.printf("level3 marker: %p\n", (void *)&marker);
}
void level2() {
  int marker = 22;
  Serial.printf("level2 marker: %p\n", (void *)&marker);
  level3();
}

// int* makeGhost() {
//   int localValue = 12345;
//   return &localValue;
// }

void somethingElse() {
  int junk[8];
  for (int i = 0; i < 8; i++)
    junk[i] = 777;
  Serial.printf("SomethingElse ran\n");
}

void eatStack(int depth) {
  char buffer[256];
  buffer[0] = (char)depth;

  if (depth % 4 == 0) {
    Serial.printf("depth %3d | free stack: %u\n", depth,
                  uxTaskGetStackHighWaterMark(NULL));
    Serial.flush();
  }
  eatStack(depth + 1);
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  int a = 1;
  int b = 1;
  int c = 1;

  // Print the addresses of the variables
  Serial.printf("&a: %p\n", (void *)&a);
  Serial.printf("&b: %p\n", (void *)&b);
  Serial.printf("&c: %p\n", (void *)&c);

  Serial.printf("about to call level1\n");

  level1();
  level1();
  level2();

  {
    int inner = 5;
    Serial.printf("inner:  %p\n", (void *)&inner);
  } // <-- 'inner' is destroyed HERE. Exactly here. At this brace.

  {
    int other = 6;
    Serial.printf("other:  %p\n", (void *)&other);
  }

  // int* ghost = makeGhost();
  // Serial.printf("ghost points to:  %p\n", (void *)ghost);
  // Serial.printf("read it now: %d\n", *ghost); // <-- This is undefined
  // behavior. The local variable in makeGhost() is destroyed when the function
  // returns, so dereferencing the pointer is invalid.

  somethingElse();
  // Serial.printf("read it again: %d\n", *ghost);

  eatStack(0);
}

void loop() {}
