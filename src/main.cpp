#include <Arduino.h>

void takesAnArray(int arr[5]) {
  Serial.printf("sizeof(arr) INSIDE: %u bytes\n", sizeof(arr));
}

// void takesAnArray2(int* arr, size_t size) {
//   Serial.printf("sizeof(arr) INSIDE: %u bytes\n", sizeof(arr));
// }

void byValue(int v) { Serial.printf("byValue &v = %p\n", (void *)&v); }

void byReference(int &v) { Serial.printf("byReference &v = %p\n", (void *)&v); }

void byPointer(int *v) { Serial.printf("byPointer &v = %p\n", (void *)&v); }

volatile int idx = 900;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  delay(1000);

  int numbers[5] = {10, 20, 30, 40, 50};

  char letters[5] = {'A', 'B', 'C', 'D', 'E'};
  int original = 10;
  int &alias = original;    // a REFERENCE
  int *pointer = &original; // a pointer, for comparison

  int *p = numbers;
  char *cp = letters;

  Serial.printf("&original = %p\n", (void *)&original);
  Serial.printf("&alias    = %p\n", (void *)&alias);
  Serial.printf("&pointer  = %p\n", (void *)&pointer);

  Serial.printf("numbers[900] = %d\n", p[idx]);

  Serial.printf("sizeof(numbers): %u bytes\n", sizeof(numbers));

  Serial.printf("sizeof(numbers) OUTSIDE: %u bytes\n", sizeof(numbers));
  takesAnArray(numbers);

  Serial.printf("p        = %p\n", (void *)p);
  Serial.printf("&numbers[0] = %p\n", (void *)&numbers[0]);
  Serial.printf("*p       = %d\n", *p);

  Serial.printf("*(p + 0) = %d\n", *(p + 0));
  Serial.printf("*(p + 1) = %d\n", *(p + 1));
  Serial.printf("*(p + 2) = %d\n", *(p + 2));

  Serial.printf("\n");
  Serial.printf("p     = %p\n", (void *)p);
  Serial.printf("p + 1 = %p\n", (void *)(p + 1));

  Serial.printf("cp     = %p\n", (void *)cp);
  Serial.printf("cp + 1 = %p\n", (void *)(cp + 1));

  Serial.printf("&original      = %p\n", (void *)&original);
  byValue(original);
  byReference(original);
  byPointer(&original);

  for (int i = 0; i < 5; i++) {
    Serial.printf("&numbers[%d] = %p\n", i, (void *)&numbers[i]);
  }
}

void loop() {
  // put your main code here, to run repeatedly:
}