#ifndef GEOROUTE_TRAVERSAL_QUEUE_H
#define GEOROUTE_TRAVERSAL_QUEUE_H

#include <iostream>

class TraversalQueue
{
public:
  TraversalQueue(int capacity = 100)
    : maxCapacity(capacity > 0 ? capacity : 1), frontIndex(0), rearIndex(-1), count(0)
  {
    values = new int[maxCapacity];
  }

  ~TraversalQueue()
  {
    delete [] values;
    values = nullptr;
  }

  bool isEmpty() const { return count == 0; }
  bool isFull() const { return count == maxCapacity; }

  bool enqueue(int value)
  {
    if(isFull())
      {
        return false;
      }
    rearIndex = (rearIndex + 1) % maxCapacity;
    values[rearIndex] = value;
    count++;
    return true;
  }

  bool dequeue(int & value)
  {
    if(isEmpty())
      {
        return false;
      }
    value = values[frontIndex];
    frontIndex = (frontIndex + 1) % maxCapacity;
    count--;
    if(count == 0)
      {
        frontIndex = 0;
        rearIndex = -1;
      }
    return true;
  }

  void display(std::ostream & out) const
  {
    int index = frontIndex;
    for(int i = 0; i < count; i++)
      {
        out << values[index];
        if(i + 1 < count)
          {
            out << " -> ";
          }
        index = (index + 1) % maxCapacity;
      }
    out << std::endl;
  }

private:
  int * values;
  int maxCapacity;
  int frontIndex;
  int rearIndex;
  int count;
};

#endif
