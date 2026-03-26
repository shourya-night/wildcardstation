#include "queue.h"

#include "diagnostics.h"

bool EventQueue::removeFirstOfType(EventType t) {
  for (size_t i = 0; i < count; ++i) {
    size_t idx = (head + i) % EVENT_QUEUE_SIZE;
    if (buf[idx].type != t) {
      continue;
    }
    for (size_t j = i; j + 1 < count; ++j) {
      size_t from = (head + j + 1) % EVENT_QUEUE_SIZE;
      size_t to = (head + j) % EVENT_QUEUE_SIZE;
      buf[to] = buf[from];
    }
    count--;
    return true;
  }
  return false;
}

bool EventQueue::enqueue(const QueueItem& item) {
  if (count >= EVENT_QUEUE_SIZE) {
    // Explicit policy: drop oldest HEARTBEAT, then oldest LOCATION_PING, never drop PANIC_ALERT.
    if (!removeFirstOfType(EventType::HEARTBEAT) && !removeFirstOfType(EventType::LOCATION_PING)) {
      diagLog("[queue] full and no droppable item, rejecting incoming type=%s", eventTypeToString(item.type));
      gDiag.queueDropped++;
      return false;
    }
    diagLog("[queue] full, dropped lower-priority event to keep critical data");
    gDiag.queueDropped++;
  }

  size_t tail = (head + count) % EVENT_QUEUE_SIZE;
  buf[tail] = item;
  count++;
  return true;
}

bool EventQueue::peek(QueueItem& out) const {
  if (count == 0) {
    return false;
  }
  out = buf[head];
  return true;
}

bool EventQueue::pop() {
  if (count == 0) {
    return false;
  }
  head = (head + 1) % EVENT_QUEUE_SIZE;
  count--;
  return true;
}

size_t EventQueue::size() const { return count; }

bool EventQueue::empty() const { return count == 0; }
