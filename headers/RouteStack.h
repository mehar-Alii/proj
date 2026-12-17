#ifndef GEOROUTE_ROUTE_STACK_H
#define GEOROUTE_ROUTE_STACK_H

#include <iostream>

class RouteStack
{
public:
  RouteStack(int capacity = 100): maxCapacity(capacity > 0 ? capacity : 1), count(0)
  {
    values = new int[maxCapacity];
  }

  ~RouteStack()
  {
    delete [] values;
    values = nullptr;
  }

  bool isEmpty() const { return count == 0; }
  bool isFull() const { return count == maxCapacity; }

  bool push(int value)
  {
    if(isFull())
      {
        return false;
      }
    values[count++] = value;
    return true;
  }

  bool pop(int & value)
  {
    if(isEmpty())
      {
        return false;
      }
    value = values[--count];
    return true;
  }

  bool top(int & value) const
  {
    if(isEmpty())
      {
        return false;
      }
    value = values[count - 1];
    return true;
  }

  void display(std::ostream & out) const
  {
    for(int i = count - 1; i >= 0; i--)
      {
        out << values[i];
        if(i > 0)
          {
            out << " -> ";
          }
      }
    out << std::endl;
  }

private:
  int * values;
  int maxCapacity;
  int count;
};

#endif
