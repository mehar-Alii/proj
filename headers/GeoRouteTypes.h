#ifndef GEOROUTE_TYPES_H
#define GEOROUTE_TYPES_H

#include <cstring>

const int GEOROUTE_NAME_LENGTH = 160;
const int GEOROUTE_TYPE_LENGTH = 40;
const double GEOROUTE_INFINITY = 1.0e100;

enum CostMode
{
  DISTANCE_COST = 1,
  BASE_TIME_COST = 2,
  SIMULATED_TIME_COST = 3
};

enum RoadStatus
{
  ROAD_OPEN = 0,
  ROAD_CONGESTED = 1,
  ROAD_BLOCKED = 2
};

struct Location
{
  int id;
  char name[GEOROUTE_NAME_LENGTH];
  double latitude;
  double longitude;

  Location()
  {
    id = -1;
    name[0] = '\0';
    latitude = 0.0;
    longitude = 0.0;
  }
};

struct Road
{
  int roadId;
  int fromId;
  int toId;
  double distanceM;
  double baseTimeS;
  char roadType[GEOROUTE_TYPE_LENGTH];
  char roadName[GEOROUTE_NAME_LENGTH];
  bool oneWay;
  RoadStatus status;
  double congestionMultiplier;

  Road()
  {
    roadId = -1;
    fromId = -1;
    toId = -1;
    distanceM = 0.0;
    baseTimeS = 0.0;
    roadType[0] = '\0';
    roadName[0] = '\0';
    oneWay = false;
    status = ROAD_OPEN;
    congestionMultiplier = 1.0;
  }
};

class RouteResult
{
public:
  bool found;
  double totalCost;
  double totalDistanceM;
  double totalTimeS;
  int verticesExpanded;
  int *locationIds;
  int pathCount;
  int pathCapacity;

  RouteResult(int capacity = 16)
  {
    found = false;
    totalCost = GEOROUTE_INFINITY;
    totalDistanceM = 0.0;
    totalTimeS = 0.0;
    verticesExpanded = 0;
    pathCapacity = capacity > 0 ? capacity : 1;
    pathCount = 0;
    locationIds = new int[pathCapacity];
  }

  RouteResult(const RouteResult & other)
  {
    copyFrom(other);
  }

  const RouteResult & operator = (const RouteResult & other)
  {
    if(this != &other)
      {
        delete [] locationIds;
        copyFrom(other);
      }
    return *this;
  }

  ~RouteResult()
  {
    delete [] locationIds;
    locationIds = nullptr;
  }

  void clear()
  {
    found = false;
    totalCost = GEOROUTE_INFINITY;
    totalDistanceM = 0.0;
    totalTimeS = 0.0;
    verticesExpanded = 0;
    pathCount = 0;
  }

  bool appendLocation(int id)
  {
    if(pathCount == pathCapacity && !resize(pathCapacity * 2))
      {
        return false;
      }
    locationIds[pathCount++] = id;
    return true;
  }

private:
  bool resize(int newCapacity)
  {
    if(newCapacity <= pathCapacity)
      {
        return true;
      }
    int * newValues = new int[newCapacity];
    if(newValues == nullptr)
      {
        return false;
      }
    for(int i = 0; i < pathCount; i++)
      {
        newValues[i] = locationIds[i];
      }
    delete [] locationIds;
    locationIds = newValues;
    pathCapacity = newCapacity;
    return true;
  }

  void copyFrom(const RouteResult & other)
  {
    found = other.found;
    totalCost = other.totalCost;
    totalDistanceM = other.totalDistanceM;
    totalTimeS = other.totalTimeS;
    verticesExpanded = other.verticesExpanded;
    pathCapacity = other.pathCapacity;
    pathCount = other.pathCount;
    locationIds = new int[pathCapacity];
    for(int i = 0; i < pathCount; i++)
      {
        locationIds[i] = other.locationIds[i];
      }
  }
};

#endif
