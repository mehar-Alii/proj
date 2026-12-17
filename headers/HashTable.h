#ifndef GEOROUTE_HASH_TABLE_H
#define GEOROUTE_HASH_TABLE_H

#include "GeoRouteTypes.h"
#include <cstring>

class IntHashEntry
{
public:
  int key;
  int value;
  IntHashEntry * next;

  IntHashEntry(int k, int v): key(k), value(v), next(nullptr) {}
};

class IntHashTable
{
public:
  IntHashTable(int size = 2003): tableSize(size > 0 ? size : 1)
  {
    table = new IntHashEntry *[tableSize];
    for(int i = 0; i < tableSize; i++)
      {
        table[i] = nullptr;
      }
  }

  ~IntHashTable() { clear(); }

  bool insert(int key, int value)
  {
    int index = hash(key);
    IntHashEntry * current = table[index];
    while(current != nullptr)
      {
        if(current->key == key)
          {
            current->value = value;
            return true;
          }
        current = current->next;
      }
    IntHashEntry * node = new IntHashEntry(key, value);
    node->next = table[index];
    table[index] = node;
    return true;
  }

  bool find(int key, int & value) const
  {
    int index = hash(key);
    IntHashEntry * current = table[index];
    while(current != nullptr)
      {
        if(current->key == key)
          {
            value = current->value;
            return true;
          }
        current = current->next;
      }
    return false;
  }

  bool contains(int key) const
  {
    int ignored;
    return find(key, ignored);
  }

  void clear()
  {
    if(table == nullptr)
      {
        return;
      }
    for(int i = 0; i < tableSize; i++)
      {
        IntHashEntry * current = table[i];
        while(current != nullptr)
          {
            IntHashEntry * nextNode = current->next;
            delete current;
            current = nextNode;
          }
        table[i] = nullptr;
      }
    delete [] table;
    table = nullptr;
  }

private:
  IntHashEntry ** table;
  int tableSize;

  int hash(int key) const
  {
    long long positive = key < 0 ? -(long long)key : key;
    return static_cast<int>(positive % tableSize);
  }
};

class StringHashEntry
{
public:
  char key[GEOROUTE_NAME_LENGTH];
  int value;
  StringHashEntry * next;

  StringHashEntry(const char * k, int v): value(v), next(nullptr)
  {
    int length = 0;
    while(k[length] != '\0' && length < GEOROUTE_NAME_LENGTH - 1)
      {
        length++;
      }
    std::memcpy(key, k, length);
    key[length] = '\0';
  }
};

class StringHashTable
{
public:
  StringHashTable(int size = 2003): tableSize(size > 0 ? size : 1)
  {
    table = new StringHashEntry *[tableSize];
    for(int i = 0; i < tableSize; i++)
      {
        table[i] = nullptr;
      }
  }

  ~StringHashTable() { clear(); }

  bool insert(const char * key, int value)
  {
    if(key == nullptr || key[0] == '\0')
      {
        return false;
      }
    int index = hash(key);
    StringHashEntry * current = table[index];
    while(current != nullptr)
      {
        if(std::strcmp(current->key, key) == 0)
          {
            current->value = value;
            return true;
          }
        current = current->next;
      }
    StringHashEntry * node = new StringHashEntry(key, value);
    node->next = table[index];
    table[index] = node;
    return true;
  }

  bool find(const char * key, int & value) const
  {
    if(key == nullptr)
      {
        return false;
      }
    int index = hash(key);
    StringHashEntry * current = table[index];
    while(current != nullptr)
      {
        if(std::strcmp(current->key, key) == 0)
          {
            value = current->value;
            return true;
          }
        current = current->next;
      }
    return false;
  }

  void clear()
  {
    if(table == nullptr)
      {
        return;
      }
    for(int i = 0; i < tableSize; i++)
      {
        StringHashEntry * current = table[i];
        while(current != nullptr)
          {
            StringHashEntry * nextNode = current->next;
            delete current;
            current = nextNode;
          }
        table[i] = nullptr;
      }
    delete [] table;
    table = nullptr;
  }

private:
  StringHashEntry ** table;
  int tableSize;

  int hash(const char * key) const
  {
    unsigned long result = 5381;
    for(int i = 0; key[i] != '\0'; i++)
      {
        result = ((result << 5) + result) +
          static_cast<unsigned char>(key[i]);
      }
    return static_cast<int>(result % tableSize);
  }
};

#endif
