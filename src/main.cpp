#include <Arduino.h>

int *makeGhost() {
  int *value = (int *)malloc(sizeof(int));
  *value = 12345;
  return value; // returning a HEAP address. Totally fine.
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());
  int *p = (int *)malloc(sizeof(int));
  *p = 12345;

  Serial.printf("p: %p\n", (void *)p);
  Serial.printf("*p: %d\n", *p);
  Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());
  free(p);

  int *ghost = makeGhost();
  Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());
  Serial.printf("ghost: %p\n", (void *)ghost);
  Serial.printf("read %d\n", *ghost); // reading a HEAP address that has been
                                      // freed. Undefined behavior.
  Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());
  free(ghost);

  Serial.printf("free heap:              %u\n", ESP.getFreeHeap());

  void *block = malloc(10000);
  Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());

  free(block);
  Serial.printf("after free:             %u\n", ESP.getFreeHeap());
}

void loop() {}
