#ifndef GEOROUTE_ROUTING_ALGORITHMS_H
#define GEOROUTE_ROUTING_ALGORITHMS_H

#include "Graph.h"
#include "MinHeap.h"
#include "RouteStack.h"
#include "TraversalQueue.h"
#include <cmath>
#include <iostream>

class RoutingAlgorithms
{
public:
  static bool dijkstra(Graph & graph, int startId, int destinationId,
                       CostMode mode, RouteResult & result)
  {
    result.clear();
    int start = graph.indexOfLocationId(startId);
    int destination = graph.indexOfLocationId(destinationId);
    if(start < 0 || destination < 0)
      {
        return false;
      }

    int n = graph.getLocationCount();
    DynamicArray<double> bestCost(n, GEOROUTE_INFINITY);
    DynamicArray<double> bestDistance(n, 0.0);
    DynamicArray<double> bestTime(n, 0.0);
    DynamicArray<int> parent(n, -1);
    DynamicArray<int> settled(n, 0);
    MinHeap heap(n + 1);
    bestCost[start] = 0.0;
    heap.insertOrUpdate(start, 0.0);

    while(!heap.isEmpty())
      {
        HeapItem item;
        heap.extractMin(item);
        int currentIndex = item.vertexIndex;
        if(settled[currentIndex] == 1)
          {
            continue;
          }
        settled[currentIndex] = 1;
        result.verticesExpanded++;
        if(currentIndex == destination)
          {
            break;
          }

        const RoadNode * edge = graph.getAdjacencyAtIndex(currentIndex).getFirst();
        while(edge != nullptr)
          {
            double edgeCost = graph.getEdgeCost(edge->data, mode);
            int nextIndex = graph.indexOfLocationId(edge->data.toId);
            if(nextIndex >= 0 && edgeCost < GEOROUTE_INFINITY / 2.0)
              {
                double candidate = bestCost[currentIndex] + edgeCost;
                if(candidate < bestCost[nextIndex])
                  {
                    bestCost[nextIndex] = candidate;
                    parent[nextIndex] = currentIndex;
                    bestDistance[nextIndex] = bestDistance[currentIndex] +
                      edge->data.distanceM;
                    double timeCost = mode == SIMULATED_TIME_COST
                      ? graph.getEdgeCost(edge->data, SIMULATED_TIME_COST)
                      : graph.getEdgeCost(edge->data, BASE_TIME_COST);
                    bestTime[nextIndex] = bestTime[currentIndex] + timeCost;
                    heap.insertOrUpdate(nextIndex, candidate);
                  }
              }
            edge = edge->next;
          }
      }

    if(bestCost[destination] >= GEOROUTE_INFINITY / 2.0)
      {
        return false;
      }
    result.found = reconstructRoute(graph, start, destination, parent, result);
    result.totalCost = bestCost[destination];
    result.totalDistanceM = bestDistance[destination];
    result.totalTimeS = bestTime[destination];
    return result.found;
  }

  static bool aStar(Graph & graph, int startId, int destinationId,
                    CostMode mode, RouteResult & result)
  {
    result.clear();
    int start = graph.indexOfLocationId(startId);
    int destination = graph.indexOfLocationId(destinationId);
    if(start < 0 || destination < 0)
      {
        return false;
      }

    int n = graph.getLocationCount();
    DynamicArray<double> gCost(n, GEOROUTE_INFINITY);
    DynamicArray<double> bestDistance(n, 0.0);
    DynamicArray<double> bestTime(n, 0.0);
    DynamicArray<int> parent(n, -1);
    DynamicArray<int> closed(n, 0);
    MinHeap heap(n + 1);
    double maximumSpeedKmh = graph.getMaximumModeledSpeedKmh();
    gCost[start] = 0.0;
    heap.insertOrUpdate(start, heuristic(graph, start, destination,
                                         mode, maximumSpeedKmh));

    while(!heap.isEmpty())
      {
        HeapItem item;
        heap.extractMin(item);
        int currentIndex = item.vertexIndex;
        if(closed[currentIndex] == 1)
          {
            continue;
          }
        closed[currentIndex] = 1;
        result.verticesExpanded++;
        if(currentIndex == destination)
          {
            break;
          }

        const RoadNode * edge = graph.getAdjacencyAtIndex(currentIndex).getFirst();
        while(edge != nullptr)
          {
            double edgeCost = graph.getEdgeCost(edge->data, mode);
            int nextIndex = graph.indexOfLocationId(edge->data.toId);
            if(nextIndex >= 0 && edgeCost < GEOROUTE_INFINITY / 2.0)
              {
                double candidate = gCost[currentIndex] + edgeCost;
                if(candidate < gCost[nextIndex])
                  {
                    gCost[nextIndex] = candidate;
                    parent[nextIndex] = currentIndex;
                    bestDistance[nextIndex] = bestDistance[currentIndex] +
                      edge->data.distanceM;
                    double timeCost = mode == SIMULATED_TIME_COST
                      ? graph.getEdgeCost(edge->data, SIMULATED_TIME_COST)
                      : graph.getEdgeCost(edge->data, BASE_TIME_COST);
                    bestTime[nextIndex] = bestTime[currentIndex] + timeCost;
                    double priority = candidate + heuristic(
                      graph, nextIndex, destination, mode, maximumSpeedKmh);
                    heap.insertOrUpdate(nextIndex, priority);
                  }
              }
            edge = edge->next;
          }
      }

    if(gCost[destination] >= GEOROUTE_INFINITY / 2.0)
      {
        return false;
      }
    result.found = reconstructRoute(graph, start, destination, parent, result);
    result.totalCost = gCost[destination];
    result.totalDistanceM = bestDistance[destination];
    result.totalTimeS = bestTime[destination];
    return result.found;
  }

  static bool bfs(Graph & graph, int startId, int destinationId,
                  RouteResult & result)
  {
    result.clear();
    int start = graph.indexOfLocationId(startId);
    int destination = graph.indexOfLocationId(destinationId);
    if(start < 0 || destination < 0)
      {
        return false;
      }

    int n = graph.getLocationCount();
    DynamicArray<int> visited(n, 0);
    DynamicArray<int> parent(n, -1);
    TraversalQueue queue(n);
    visited[start] = 1;
    queue.enqueue(start);

    while(!queue.isEmpty())
      {
        int currentIndex;
        queue.dequeue(currentIndex);
        result.verticesExpanded++;
        if(currentIndex == destination)
          {
            break;
          }
        const RoadNode * edge = graph.getAdjacencyAtIndex(currentIndex).getFirst();
        while(edge != nullptr)
          {
            int nextIndex = graph.indexOfLocationId(edge->data.toId);
            if(nextIndex >= 0 && visited[nextIndex] == 0 &&
               graph.getEdgeCost(edge->data, BASE_TIME_COST) <
               GEOROUTE_INFINITY / 2.0)
              {
                visited[nextIndex] = 1;
                parent[nextIndex] = currentIndex;
                queue.enqueue(nextIndex);
              }
            edge = edge->next;
          }
      }

    result.found = reconstructRoute(graph, start, destination, parent, result);
    if(result.found)
      {
        result.totalCost = result.pathCount - 1;
        calculateTraversalMetrics(graph, result);
      }
    return result.found;
  }

  static bool dfs(Graph & graph, int startId, int destinationId,
                  RouteResult & result)
  {
    result.clear();
    int start = graph.indexOfLocationId(startId);
    int destination = graph.indexOfLocationId(destinationId);
    if(start < 0 || destination < 0)
      {
        return false;
      }

    int n = graph.getLocationCount();
    DynamicArray<int> discovered(n, 0);
    DynamicArray<int> parent(n, -1);
    RouteStack stack(n);
    stack.push(start);
    discovered[start] = 1;

    while(!stack.isEmpty())
      {
        int currentIndex;
        stack.pop(currentIndex);
        result.verticesExpanded++;
        if(currentIndex == destination)
          {
            break;
          }
        const RoadNode * edge = graph.getAdjacencyAtIndex(currentIndex).getFirst();
        while(edge != nullptr)
          {
            int nextIndex = graph.indexOfLocationId(edge->data.toId);
            if(nextIndex >= 0 && discovered[nextIndex] == 0 &&
               graph.getEdgeCost(edge->data, BASE_TIME_COST) <
               GEOROUTE_INFINITY / 2.0)
              {
                discovered[nextIndex] = 1;
                parent[nextIndex] = currentIndex;
                stack.push(nextIndex);
              }
            edge = edge->next;
          }
      }

    result.found = reconstructRoute(graph, start, destination, parent, result);
    if(result.found)
      {
        result.totalCost = result.pathCount - 1;
        calculateTraversalMetrics(graph, result);
      }
    return result.found;
  }

private:
  static bool calculateTraversalMetrics(const Graph & graph,
                                        RouteResult & result)
  {
    result.totalDistanceM = 0.0;
    result.totalTimeS = 0.0;
    for(int i = 0; i + 1 < result.pathCount; i++)
      {
        const RoadLinkedList * roads = graph.getAdjacencyForLocation(
          result.locationIds[i]);
        if(roads == nullptr)
          {
            return false;
          }
        const RoadNode * current = roads->getFirst();
        bool found = false;
        while(current != nullptr)
          {
            if(current->data.toId == result.locationIds[i + 1] &&
               current->data.status != ROAD_BLOCKED)
              {
                result.totalDistanceM += current->data.distanceM;
                result.totalTimeS += current->data.baseTimeS;
                found = true;
                break;
              }
            current = current->next;
          }
        if(!found)
          {
            return false;
          }
      }
    return true;
  }

  static double heuristic(const Graph & graph, int current, int destination,
                          CostMode mode, double maximumSpeedKmh)
  {
    const Location & from = graph.getLocationAtIndex(current);
    const Location & to = graph.getLocationAtIndex(destination);
    double distance = haversineMeters(from.latitude, from.longitude,
                                      to.latitude, to.longitude);
    if(mode == DISTANCE_COST)
      {
        return distance;
      }
    double speedMps = maximumSpeedKmh * 1000.0 / 3600.0;
    return speedMps > 0.0 ? distance / speedMps : 0.0;
  }

  static double haversineMeters(double latitude1, double longitude1,
                                double latitude2, double longitude2)
  {
    const double earthRadiusM = 6371000.0;
    double lat1 = latitude1 * 3.14159265358979323846 / 180.0;
    double lat2 = latitude2 * 3.14159265358979323846 / 180.0;
    double deltaLat = (latitude2 - latitude1) *
      3.14159265358979323846 / 180.0;
    double deltaLon = (longitude2 - longitude1) *
      3.14159265358979323846 / 180.0;
    double value = std::sin(deltaLat / 2.0) * std::sin(deltaLat / 2.0) +
      std::cos(lat1) * std::cos(lat2) *
      std::sin(deltaLon / 2.0) * std::sin(deltaLon / 2.0);
    return 2.0 * earthRadiusM * std::asin(std::sqrt(value));
  }

  static bool reconstructRoute(const Graph & graph, int start, int destination,
                               const DynamicArray<int> & parent,
                               RouteResult & result)
  {
    RouteStack stack(graph.getLocationCount() + 1);
    int current = destination;
    int steps = 0;
    while(current >= 0 && steps <= graph.getLocationCount())
      {
        stack.push(graph.getLocationAtIndex(current).id);
        if(current == start)
          {
            break;
          }
        current = parent[current];
        steps++;
      }
    if(current != start)
      {
        return false;
      }

    int locationId;
    while(stack.pop(locationId))
      {
        result.appendLocation(locationId);
      }
    return result.pathCount > 0;
  }
};

#endif
