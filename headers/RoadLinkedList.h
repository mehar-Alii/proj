#ifndef GEOROUTE_ROAD_LINKED_LIST_H
#define GEOROUTE_ROAD_LINKED_LIST_H

#include "GeoRouteTypes.h"
#include <iostream>

class RoadNode
{
public:
  Road data;
  RoadNode * next;

  RoadNode(const Road & road): data(road), next(nullptr) {}
};

class RoadLinkedList
{
public:
  RoadLinkedList(): first(nullptr), last(nullptr), count(0) {}

  RoadLinkedList(const RoadLinkedList & other)
    : first(nullptr), last(nullptr), count(0)
  {
    copyList(other);
  }

  const RoadLinkedList & operator = (const RoadLinkedList & other)
  {
    if(this != &other)
      {
        deleteList();
        copyList(other);
      }
    return *this;
  }

  ~RoadLinkedList()
  {
    deleteList();
  }

  bool insertAtLast(const Road & road)
  {
    RoadNode * node = new RoadNode(road);
    if(first == nullptr)
      {
        first = node;
        last = node;
      }
    else
      {
        last->next = node;
        last = node;
      }
    count++;
    return true;
  }

  bool isEmpty() const { return first == nullptr; }
  int size() const { return count; }
  RoadNode * getFirst() { return first; }
  const RoadNode * getFirst() const { return first; }

  bool updateStatus(int roadId, RoadStatus newStatus,
                    double congestionMultiplier = 1.0)
  {
    bool updated = false;
    RoadNode * current = first;
    while(current != nullptr)
      {
        if(current->data.roadId == roadId)
          {
            current->data.status = newStatus;
            current->data.congestionMultiplier = congestionMultiplier;
            updated = true;
          }
        current = current->next;
      }
    return updated;
  }

  void display(std::ostream & out) const
  {
    const RoadNode * current = first;
    while(current != nullptr)
      {
        out << current->data.toId;
        if(current->next != nullptr)
          {
            out << " -> ";
          }
        current = current->next;
      }
    out << std::endl;
  }

private:
  RoadNode * first;
  RoadNode * last;
  int count;

  void deleteList()
  {
    RoadNode * current = first;
    while(current != nullptr)
      {
        RoadNode * nextNode = current->next;
        delete current;
        current = nextNode;
      }
    first = nullptr;
    last = nullptr;
    count = 0;
  }

  void copyList(const RoadLinkedList & other)
  {
    const RoadNode * current = other.first;
    while(current != nullptr)
      {
        insertAtLast(current->data);
        current = current->next;
      }
  }
};

#endif
