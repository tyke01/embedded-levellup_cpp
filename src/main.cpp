#include <Arduino.h>

const uint8_t BUF_SIZE = 8;

struct RingBuffer {
  uint8_t data[BUF_SIZE];
  uint8_t head;
  uint8_t tail;

  bool isEmpty() const { return head == tail; }
  bool isFull() const { return ((head + 1) % BUF_SIZE) == tail; }

  bool push(uint8_t value) {
    if (isFull())
      return false; // refuse. Don't corrupt.
    data[head] = value;
    head = (head + 1) % BUF_SIZE;
    return true;
  }

  bool pop(uint8_t *out) {
    if (isEmpty())
      return false;
    *out = data[tail];
    tail = (tail + 1) % BUF_SIZE;
    return true;
  }

  bool pushOverwrite(uint8_t value) {
    if (isFull()) {
      uint8_t discard;
      pop(&discard);
    }
    return push(value);
  }

  uint8_t available() { return (head - tail + BUF_SIZE) % BUF_SIZE; }
};

RingBuffer rxBuf;
RingBuffer txBuf;

void setup() {
  Serial.begin(115200);

  rxBuf.push(42);
  Serial.printf("rx available: %u, tx available: %u\n", rxBuf.available(),
                txBuf.available());
}

void loop() {}