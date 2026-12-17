#ifndef GEOROUTE_MIN_HEAP_H
#define GEOROUTE_MIN_HEAP_H

#include <iostream>

class HeapItem
{
public:
  int vertexIndex;
  double priority;

  HeapItem(int vertex = -1, double p = 0.0)
    : vertexIndex(vertex), priority(p) {}
};

class MinHeap
{
public:
  MinHeap(int capacity = 100): maxCapacity(capacity > 0 ? capacity : 1), count(0)
  {
    values = new HeapItem[maxCapacity];
  }

  ~MinHeap()
  {
    delete [] values;
    values = nullptr;
  }

  bool isEmpty() const { return count == 0; }
  int size() const { return count; }

  bool insertOrUpdate(int vertexIndex, double priority)
  {
    int position = findVertex(vertexIndex);
    if(position >= 0)
      {
        if(priority < values[position].priority)
          {
            values[position].priority = priority;
            heapifyUp(position);
          }
        return true;
      }
    if(count == maxCapacity)
      {
        return false;
      }
    values[count] = HeapItem(vertexIndex, priority);
    heapifyUp(count);
    count++;
    return true;
  }

  bool extractMin(HeapItem & item)
  {
    if(isEmpty())
      {
        return false;
      }
    item = values[0];
    count--;
    if(count > 0)
      {
        values[0] = values[count];
        heapifyDown(0);
      }
    return true;
  }

  void display(std::ostream & out) const
  {
    for(int i = 0; i < count; i++)
      {
        out << "(" << values[i].vertexIndex << ", "
            << values[i].priority << ") ";
      }
    out << std::endl;
  }

private:
  HeapItem * values;
  int maxCapacity;
  int count;

  int findVertex(int vertexIndex) const
  {
    for(int i = 0; i < count; i++)
      {
        if(values[i].vertexIndex == vertexIndex)
          {
            return i;
          }
      }
    return -1;
  }

  void swapItems(int first, int second)
  {
    HeapItem temporary = values[first];
    values[first] = values[second];
    values[second] = temporary;
  }

  void heapifyUp(int position)
  {
    int current = position;
    while(current > 0)
      {
        int parent = (current - 1) / 2;
        if(values[parent].priority <= values[current].priority)
          {
            break;
          }
        swapItems(parent, current);
        current = parent;
      }
  }

  void heapifyDown(int position)
  {
    int current = position;
    while(true)
      {
        int left = current * 2 + 1;
        int right = current * 2 + 2;
        int smallest = current;
        if(left < count && values[left].priority < values[smallest].priority)
          {
            smallest = left;
          }
        if(right < count && values[right].priority < values[smallest].priority)
          {
            smallest = right;
          }
        if(smallest == current)
          {
            break;
          }
        swapItems(current, smallest);
        current = smallest;
      }
  }
};

#endif
