#ifndef GEOROUTE_GRAPH_H
#define GEOROUTE_GRAPH_H

#include "GeoRouteTypes.h"
#include "DynamicArray.h"
#include "RoadLinkedList.h"
#include "HashTable.h"
#include <cmath>
#include <iostream>

class Graph
{
public:
  Graph(int maximumLocations = 1000)
    : locations(maximumLocations), adjacencyCapacity(maximumLocations),
      idToIndex(2003), nameToId(2003), roadIds(4001)
  {
    adjacency = new RoadLinkedList[adjacencyCapacity];
  }

  ~Graph()
  {
    delete [] adjacency;
    adjacency = nullptr;
  }

  bool addLocation(const Location & location)
  {
    if(idToIndex.contains(location.id))
      {
        return false;
      }
    int index = locations.size();
    if(index >= adjacencyCapacity || !locations.pushBack(location))
      {
        return false;
      }
    idToIndex.insert(location.id, index);
    if(location.name[0] != '\0')
      {
        nameToId.insert(location.name, location.id);
      }
    return true;
  }

  bool addRoad(const Road & road)
  {
    if(road.roadId <= 0 || roadIds.contains(road.roadId))
      {
        return false;
      }
    int fromIndex = indexOfLocationId(road.fromId);
    if(fromIndex < 0 || indexOfLocationId(road.toId) < 0)
      {
        return false;
      }
    if(!adjacency[fromIndex].insertAtLast(road))
      {
        return false;
      }
    roadIds.insert(road.roadId, fromIndex);
    return true;
  }

  int getLocationCount() const { return locations.size(); }

  int getRoadCount() const
  {
    int total = 0;
    for(int i = 0; i < locations.size(); i++)
      {
        total += adjacency[i].size();
      }
    return total;
  }

  int indexOfLocationId(int locationId) const
  {
    int index = -1;
    if(idToIndex.find(locationId, index))
      {
        return index;
      }
    return -1;
  }

  int findLocationIdByName(const char * name) const
  {
    int id = -1;
    if(nameToId.find(name, id))
      {
        return id;
      }
    return -1;
  }

  const Location & getLocationAtIndex(int index) const
  {
    return locations[index];
  }

  Location & getLocationAtIndex(int index)
  {
    return locations[index];
  }

  const RoadLinkedList & getAdjacencyAtIndex(int index) const
  {
    return adjacency[index];
  }

  RoadLinkedList & getAdjacencyAtIndex(int index)
  {
    return adjacency[index];
  }

  const RoadLinkedList * getAdjacencyForLocation(int locationId) const
  {
    int index = indexOfLocationId(locationId);
    if(index < 0)
      {
        return nullptr;
      }
    return &adjacency[index];
  }

  bool hasDirectedRoad(int fromId, int toId) const
  {
    const RoadLinkedList * roads = getAdjacencyForLocation(fromId);
    if(roads == nullptr)
      {
        return false;
      }
    const RoadNode * current = roads->getFirst();
    while(current != nullptr)
      {
        if(current->data.toId == toId)
          {
            return true;
          }
        current = current->next;
      }
    return false;
  }

  // The CSV stores each direction as its own directed edge. An edge marked
  // oneWay=no must therefore have a matching reverse row.
  bool validateUndirectedRoads(std::ostream & out = std::cerr) const
  {
    bool valid = true;
    for(int i = 0; i < locations.size(); i++)
      {
        const RoadNode * current = adjacency[i].getFirst();
        while(current != nullptr)
          {
            const Road & road = current->data;
            if(!road.oneWay && !hasDirectedRoad(road.toId, road.fromId))
              {
                out << "Missing reverse road for road ID " << road.roadId
                    << " (" << road.fromId << " -> " << road.toId
                    << ")" << std::endl;
                valid = false;
              }
            current = current->next;
          }
      }
    return valid;
  }

  bool setRoadStatus(int roadId, RoadStatus status,
                     double congestionMultiplier = 1.0)
  {
    bool updated = false;
    for(int i = 0; i < locations.size(); i++)
      {
        if(adjacency[i].updateStatus(roadId, status, congestionMultiplier))
          {
            updated = true;
          }
      }
    return updated;
  }

  void resetRoadStatuses()
  {
    for(int i = 0; i < locations.size(); i++)
      {
        RoadNode * current = adjacency[i].getFirst();
        while(current != nullptr)
          {
            current->data.status = ROAD_OPEN;
            current->data.congestionMultiplier = 1.0;
            current = current->next;
          }
      }
  }

  double getEdgeCost(const Road & road, CostMode mode) const
  {
    if(road.status == ROAD_BLOCKED)
      {
        return GEOROUTE_INFINITY;
      }
    if(mode == DISTANCE_COST)
      {
        return road.distanceM;
      }
    if(mode == SIMULATED_TIME_COST && road.status == ROAD_CONGESTED)
      {
        return road.baseTimeS * road.congestionMultiplier;
      }
    return road.baseTimeS;
  }

  double getMaximumModeledSpeedKmh() const
  {
    double maximumSpeed = 1.0;
    for(int i = 0; i < locations.size(); i++)
      {
        const RoadNode * current = adjacency[i].getFirst();
        while(current != nullptr)
          {
            if(current->data.baseTimeS > 0.0)
              {
                double speed = current->data.distanceM /
                  current->data.baseTimeS * 3.6;
                if(speed > maximumSpeed)
                  {
                    maximumSpeed = speed;
                  }
              }
            current = current->next;
          }
      }
    return maximumSpeed;
  }

  void display(std::ostream & out) const
  {
    for(int i = 0; i < locations.size(); i++)
      {
        out << locations[i].id << " (" << locations[i].name << "): ";
        adjacency[i].display(out);
      }
  }

private:
  DynamicArray<Location> locations;
  RoadLinkedList * adjacency;
  int adjacencyCapacity;
  IntHashTable idToIndex;
  StringHashTable nameToId;
  IntHashTable roadIds;
};

#endif
