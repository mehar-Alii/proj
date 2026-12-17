#ifndef GEOROUTE_DYNAMIC_ARRAY_H
#define GEOROUTE_DYNAMIC_ARRAY_H

#include <iostream>

template <class T>
class DynamicArray
{
public:
  DynamicArray(int initialCapacity = 10)
  {
    capacity = initialCapacity > 0 ? initialCapacity : 1;
    count = 0;
    values = new T[capacity];
  }

  DynamicArray(int size, const T & defaultValue)
  {
    capacity = size > 0 ? size : 1;
    count = size > 0 ? size : 0;
    values = new T[capacity];
    fill(defaultValue);
  }

  DynamicArray(const DynamicArray<T> & other)
  {
    capacity = other.capacity;
    count = other.count;
    values = new T[capacity];
    for(int i = 0; i < count; i++)
      {
        values[i] = other.values[i];
      }
  }

  const DynamicArray<T> & operator = (const DynamicArray<T> & other)
  {
    if(this != &other)
      {
        delete [] values;
        capacity = other.capacity;
        count = other.count;
        values = new T[capacity];
        for(int i = 0; i < count; i++)
          {
            values[i] = other.values[i];
          }
      }
    return *this;
  }

  ~DynamicArray()
  {
    delete [] values;
    values = nullptr;
  }

  bool pushBack(const T & value)
  {
    if(count == capacity && !resize(capacity * 2))
      {
        return false;
      }
    values[count++] = value;
    return true;
  }

  bool popBack(T & value)
  {
    if(count == 0)
      {
        return false;
      }
    value = values[count - 1];
    count--;
    return true;
  }

  void fill(const T & value)
  {
    for(int i = 0; i < count; i++)
      {
        values[i] = value;
      }
  }

  T & operator [] (int index)
  {
    return values[index];
  }

  const T & operator [] (int index) const
  {
    return values[index];
  }

  int size() const { return count; }
  int getCapacity() const { return capacity; }
  bool isEmpty() const { return count == 0; }

  void display(std::ostream & out) const
  {
    for(int i = 0; i < count; i++)
      {
        out << values[i];
        if(i + 1 < count)
          {
            out << " -> ";
          }
      }
    out << std::endl;
  }

private:
  T * values;
  int count;
  int capacity;

  bool resize(int newCapacity)
  {
    T * newValues = new T[newCapacity];
    if(newValues == nullptr)
      {
        return false;
      }
    for(int i = 0; i < count; i++)
      {
        newValues[i] = values[i];
      }
    delete [] values;
    values = newValues;
    capacity = newCapacity;
    return true;
  }
};

#endif
