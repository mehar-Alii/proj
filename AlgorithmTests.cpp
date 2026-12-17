#include "headers/GeoRoute.h"
#include <iostream>

class AlgorithmTestRunner
{
public:
  AlgorithmTestRunner(): passed(0), failed(0) {}

  void check(bool condition, const char * description)
  {
    if(condition)
      {
        passed++;
        std::cout << "PASS: " << description << std::endl;
      }
    else
      {
        failed++;
        std::cout << "FAIL: " << description << std::endl;
      }
  }

  int finish() const
  {
    std::cout << "\nAlgorithm integration test summary" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
  }

private:
  int passed;
  int failed;
};

int findDirectedRoadId(const Graph & graph, int fromId, int toId)
{
  const RoadLinkedList * roads = graph.getAdjacencyForLocation(fromId);
  if(roads == nullptr)
    {
      return -1;
    }
  const RoadNode * current = roads->getFirst();
  while(current != nullptr)
    {
      if(current->data.toId == toId)
        {
          return current->data.roadId;
        }
      current = current->next;
    }
  return -1;
}

bool routeStartsAndEnds(const RouteResult & result, int startId, int destinationId)
{
  return result.found && result.pathCount > 0 &&
    result.locationIds[0] == startId &&
    result.locationIds[result.pathCount - 1] == destinationId;
}

bool routeContainsPair(const RouteResult & result, int fromId, int toId)
{
  for(int i = 0; i + 1 < result.pathCount; i++)
    {
      if(result.locationIds[i] == fromId &&
         result.locationIds[i + 1] == toId)
        {
          return true;
        }
    }
  return false;
}

void testDatasetLoad(AlgorithmTestRunner & tests, Graph & graph)
{
  bool locationsLoaded = CSVLoader::loadLocations("data/locations.csv", graph);
  bool roadsLoaded = CSVLoader::loadRoads("data/roads.csv", graph);
  tests.check(locationsLoaded && roadsLoaded,
              "Real GeoRoute CSV files load successfully");
  tests.check(graph.getLocationCount() == 712,
              "Loaded location count is 712");
  tests.check(graph.indexOfLocationId(712) >= 0,
              "UCP Main Gate location ID is available");
  tests.check(graph.findLocationIdByName("UCP Main Gate") == 712,
              "Location hash table resolves UCP Main Gate");
  tests.check(graph.getRoadCount() == 1220,
              "Loaded directed road count is 1220");
  tests.check(graph.validateUndirectedRoads(),
              "Undirected CSV roads have reverse rows");
}

void testDijkstraAndAStar(AlgorithmTestRunner & tests, Graph & graph,
                          int startId, int destinationId)
{
  RouteResult dijkstraDistance;
  RouteResult aStarDistance;
  bool dijkstraFound = RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, DISTANCE_COST, dijkstraDistance);
  bool aStarFound = RoutingAlgorithms::aStar(
    graph, startId, destinationId, DISTANCE_COST, aStarDistance);

  tests.check(routeStartsAndEnds(dijkstraDistance, startId, destinationId),
              "Dijkstra returns a route with correct endpoints");
  tests.check(routeStartsAndEnds(aStarDistance, startId, destinationId),
              "A* returns a route with correct endpoints");
  tests.check(dijkstraFound && aStarFound &&
              dijkstraDistance.totalCost == aStarDistance.totalCost,
              "Dijkstra and A* agree on minimum distance cost");
  tests.check(aStarDistance.verticesExpanded <=
              dijkstraDistance.verticesExpanded,
              "A* does not expand more vertices on the distance test");

  RouteResult dijkstraTime;
  RouteResult aStarTime;
  dijkstraFound = RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, BASE_TIME_COST, dijkstraTime);
  aStarFound = RoutingAlgorithms::aStar(
    graph, startId, destinationId, BASE_TIME_COST, aStarTime);
  tests.check(dijkstraFound && aStarFound &&
              dijkstraTime.totalCost == aStarTime.totalCost,
              "Dijkstra and A* agree on minimum base-time cost");
}

void testTraversals(AlgorithmTestRunner & tests, Graph & graph,
                    int startId, int destinationId)
{
  RouteResult bfsResult;
  RouteResult dfsResult;
  bool bfsFound = RoutingAlgorithms::bfs(
    graph, startId, destinationId, bfsResult);
  bool dfsFound = RoutingAlgorithms::dfs(
    graph, startId, destinationId, dfsResult);
  tests.check(bfsFound && routeStartsAndEnds(bfsResult, startId, destinationId),
              "BFS reaches the destination with correct endpoints");
  tests.check(dfsFound && routeStartsAndEnds(dfsResult, startId, destinationId),
              "DFS reaches the destination with correct endpoints");
  tests.check(bfsFound && bfsResult.totalDistanceM > 0.0 &&
              bfsResult.totalTimeS > 0.0,
              "BFS reports route distance and time");
  tests.check(dfsFound && dfsResult.totalDistanceM > 0.0 &&
              dfsResult.totalTimeS > 0.0,
              "DFS reports route distance and time");
}

void testEdgeCases(AlgorithmTestRunner & tests, Graph & graph, int startId)
{
  RouteResult sameLocation;
  bool sameFound = RoutingAlgorithms::dijkstra(
    graph, startId, startId, DISTANCE_COST, sameLocation);
  tests.check(sameFound && sameLocation.pathCount == 1 &&
              sameLocation.totalCost == 0.0,
              "Same start and destination returns a zero-cost route");

  RouteResult unknownStart;
  RouteResult unknownDestination;
  bool unknownStartFound = RoutingAlgorithms::dijkstra(
    graph, -999, startId, DISTANCE_COST, unknownStart);
  bool unknownDestinationFound = RoutingAlgorithms::aStar(
    graph, startId, -999, DISTANCE_COST, unknownDestination);
  tests.check(!unknownStartFound && !unknownDestinationFound,
              "Unknown locations are rejected safely");
}

void testRoadUpdates(AlgorithmTestRunner & tests, Graph & graph,
                     int startId, int destinationId)
{
  RouteResult original;
  bool originalFound = RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, DISTANCE_COST, original);
  tests.check(originalFound, "Baseline route exists before road updates");
  if(!originalFound || original.pathCount < 2)
    {
      return;
    }

  int blockedFrom = original.locationIds[0];
  int blockedTo = original.locationIds[1];
  int roadId = findDirectedRoadId(graph, blockedFrom, blockedTo);
  tests.check(roadId >= 0, "A route edge can be resolved to a road ID");
  if(roadId < 0)
    {
      return;
    }

  bool blocked = graph.setRoadStatus(roadId, ROAD_BLOCKED);
  tests.check(blocked, "A selected road can be blocked");
  RouteResult afterBlock;
  RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, DISTANCE_COST, afterBlock);
  tests.check(!routeContainsPair(afterBlock, blockedFrom, blockedTo),
              "Blocked road is not used by a recalculated route");

  graph.resetRoadStatuses();
  RouteResult afterReset;
  RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, DISTANCE_COST, afterReset);
  tests.check(routeStartsAndEnds(afterReset, startId, destinationId),
              "Resetting road statuses restores route availability");

  bool congested = graph.setRoadStatus(roadId, ROAD_CONGESTED, 2.0);
  RouteResult simulated;
  bool simulatedFound = RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, SIMULATED_TIME_COST, simulated);
  tests.check(congested && simulatedFound,
              "Congested road status supports simulated-time routing");
  graph.resetRoadStatuses();
}

int main()
{
  AlgorithmTestRunner tests;
  std::cout << "===== GeoRoute Algorithm Integration Tests =====" << std::endl;

  Graph graph(1000);
  testDatasetLoad(tests, graph);

  int startId = 712; // UCP Main Gate
  int destinationId = graph.findLocationIdByName("Bisharat Chowk");
  tests.check(destinationId >= 0,
              "Named destination Bisharat Chowk is available");

  if(destinationId >= 0)
    {
      testDijkstraAndAStar(tests, graph, startId, destinationId);
      testTraversals(tests, graph, startId, destinationId);
      testRoadUpdates(tests, graph, startId, destinationId);
    }
  testEdgeCases(tests, graph, startId);

  return tests.finish();
}
