#pragma once

#include <Arduino.h>
#include "config.h"
#include "types.h"

class EventQueue {
 public:
  bool enqueue(const QueueItem& item);
  bool peek(QueueItem& out) const;
  bool pop();
  size_t size() const;
  bool empty() const;

 private:
  bool removeFirstOfType(EventType t);

  QueueItem buf[EVENT_QUEUE_SIZE] = {};
  size_t head = 0;
  size_t count = 0;
};
