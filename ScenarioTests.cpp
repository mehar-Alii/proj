#include "headers/GeoRoute.h"
#include <iostream>

class ScenarioTestRunner
{
public:
  ScenarioTestRunner(): passed(0), failed(0) {}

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
    std::cout << "\nControlled graph test summary" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
  }

private:
  int passed;
  int failed;
};

void addLocation(Graph & graph, int id, const char * name,
                 double latitude, double longitude)
{
  Location location;
  location.id = id;
  std::strncpy(location.name, name, GEOROUTE_NAME_LENGTH - 1);
  location.name[GEOROUTE_NAME_LENGTH - 1] = '\0';
  location.latitude = latitude;
  location.longitude = longitude;
  graph.addLocation(location);
}

void addDirectedRoad(Graph & graph, int roadId, int fromId, int toId,
                     double distanceM, double baseTimeS)
{
  Road road;
  road.roadId = roadId;
  road.fromId = fromId;
  road.toId = toId;
  road.distanceM = distanceM;
  road.baseTimeS = baseTimeS;
  std::strncpy(road.roadType, "test", GEOROUTE_TYPE_LENGTH - 1);
  std::strncpy(road.roadName, "Controlled Test Road",
               GEOROUTE_NAME_LENGTH - 1);
  road.oneWay = true;
  road.status = ROAD_OPEN;
  road.congestionMultiplier = 1.0;
  graph.addRoad(road);
}

void buildControlledGraph(Graph & graph)
{
  // Nodes 1-4: two alternatives from Start to Destination.
  addLocation(graph, 1, "Start", 31.4400, 74.2600);
  addLocation(graph, 2, "Short Slow Route", 31.4401, 74.2600);
  addLocation(graph, 3, "Long Fast Route", 31.4400, 74.2601);
  addLocation(graph, 4, "Destination", 31.4401, 74.2601);

  // Node 5 is intentionally isolated for the no-path test.
  addLocation(graph, 5, "Isolated", 31.4402, 74.2601);

  // Nodes 6-9: two equal-cost alternatives.
  addLocation(graph, 6, "Equal Start", 31.4402, 74.2600);
  addLocation(graph, 7, "Equal Route A", 31.4403, 74.2600);
  addLocation(graph, 8, "Equal Route B", 31.4402, 74.2601);
  addLocation(graph, 9, "Equal Destination", 31.4403, 74.2601);

  // Shorter distance, but slower: total distance 200, total time 200.
  addDirectedRoad(graph, 101, 1, 2, 100.0, 100.0);
  addDirectedRoad(graph, 102, 2, 4, 100.0, 100.0);

  // Longer distance, but faster: total distance 400, total time 40.
  addDirectedRoad(graph, 103, 1, 3, 200.0, 20.0);
  addDirectedRoad(graph, 104, 3, 4, 200.0, 20.0);

  // Two equal-cost paths from 6 to 9: both total distance 100 and time 20.
  addDirectedRoad(graph, 201, 6, 7, 50.0, 10.0);
  addDirectedRoad(graph, 202, 7, 9, 50.0, 10.0);
  addDirectedRoad(graph, 203, 6, 8, 50.0, 10.0);
  addDirectedRoad(graph, 204, 8, 9, 50.0, 10.0);
}

bool hasPair(const RouteResult & result, int fromId, int toId)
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

bool approxEqual(double first, double second)
{
  double difference = first - second;
  if(difference < 0.0)
    {
      difference = -difference;
    }
  return difference < 0.000001;
}

void testDistanceAndTimeObjectives(ScenarioTestRunner & tests,
                                   Graph & graph)
{
  RouteResult distanceResult;
  RouteResult timeResult;
  RoutingAlgorithms::dijkstra(
    graph, 1, 4, DISTANCE_COST, distanceResult);
  RoutingAlgorithms::dijkstra(
    graph, 1, 4, BASE_TIME_COST, timeResult);

  tests.check(distanceResult.found && distanceResult.totalCost == 200.0,
              "Distance routing chooses the shorter route");
  tests.check(hasPair(distanceResult, 1, 2),
              "Distance route uses the short slow branch");
  tests.check(timeResult.found && timeResult.totalCost == 40.0,
              "Time routing chooses the faster route");
  tests.check(hasPair(timeResult, 1, 3),
              "Time route uses the long fast branch");
}

void testOneWayRestriction(ScenarioTestRunner & tests, Graph & graph)
{
  RouteResult backwardRoute;
  bool found = RoutingAlgorithms::dijkstra(
    graph, 4, 2, DISTANCE_COST, backwardRoute);
  tests.check(!found,
              "A one-way road cannot be traversed in reverse");
}

void testBlockedRoadAndAlternate(ScenarioTestRunner & tests, Graph & graph)
{
  bool blocked = graph.setRoadStatus(101, ROAD_BLOCKED);
  RouteResult alternate;
  bool found = RoutingAlgorithms::dijkstra(
    graph, 1, 4, DISTANCE_COST, alternate);
  tests.check(blocked, "The selected road can be marked blocked");
  tests.check(found && alternate.totalCost == 400.0,
              "Blocking the short branch selects an alternate route");
  tests.check(!hasPair(alternate, 1, 2),
              "The blocked road is not used by the alternate route");
  graph.resetRoadStatuses();
}

void testCongestion(ScenarioTestRunner & tests, Graph & graph)
{
  bool congested = graph.setRoadStatus(101, ROAD_CONGESTED, 3.0);
  RouteResult simulated;
  bool found = RoutingAlgorithms::dijkstra(
    graph, 1, 4, SIMULATED_TIME_COST, simulated);
  tests.check(congested && found && simulated.totalCost == 40.0,
              "Congestion makes the faster branch preferable");
  graph.resetRoadStatuses();
}

void testNoPathAndSameLocation(ScenarioTestRunner & tests, Graph & graph)
{
  RouteResult noPath;
  bool noPathFound = RoutingAlgorithms::dijkstra(
    graph, 1, 5, DISTANCE_COST, noPath);
  tests.check(!noPathFound, "Unreachable destination reports no path");

  RouteResult sameLocation;
  bool sameFound = RoutingAlgorithms::aStar(
    graph, 1, 1, DISTANCE_COST, sameLocation);
  tests.check(sameFound && sameLocation.pathCount == 1 &&
              sameLocation.totalCost == 0.0,
              "Same start and destination returns zero cost");
}

void testEqualCostRoutes(ScenarioTestRunner & tests, Graph & graph)
{
  RouteResult dijkstraResult;
  RouteResult aStarResult;
  bool dijkstraFound = RoutingAlgorithms::dijkstra(
    graph, 6, 9, DISTANCE_COST, dijkstraResult);
  bool aStarFound = RoutingAlgorithms::aStar(
    graph, 6, 9, DISTANCE_COST, aStarResult);
  tests.check(dijkstraFound && dijkstraResult.totalCost == 100.0,
              "Dijkstra accepts one of two equal-cost routes");
  tests.check(aStarFound && aStarResult.totalCost == 100.0,
              "A* accepts one of two equal-cost routes");
  tests.check(dijkstraFound && aStarFound &&
              approxEqual(dijkstraResult.totalCost, aStarResult.totalCost),
              "Dijkstra and A* agree when routes have equal cost");
}

void testAStarAgreement(ScenarioTestRunner & tests, Graph & graph)
{
  RouteResult dijkstraResult;
  RouteResult aStarResult;
  RoutingAlgorithms::dijkstra(
    graph, 1, 4, DISTANCE_COST, dijkstraResult);
  RoutingAlgorithms::aStar(
    graph, 1, 4, DISTANCE_COST, aStarResult);
  tests.check(dijkstraResult.found && aStarResult.found &&
              approxEqual(dijkstraResult.totalCost, aStarResult.totalCost),
              "A* and Dijkstra agree on the controlled graph");
}

void testTraversals(ScenarioTestRunner & tests, Graph & graph)
{
  RouteResult bfsResult;
  RouteResult dfsResult;
  bool bfsFound = RoutingAlgorithms::bfs(graph, 1, 4, bfsResult);
  bool dfsFound = RoutingAlgorithms::dfs(graph, 1, 4, dfsResult);
  tests.check(bfsFound && bfsResult.pathCount > 0,
              "BFS reaches the destination");
  tests.check(dfsFound && dfsResult.pathCount > 0,
              "DFS reaches the destination");
}

int main()
{
  ScenarioTestRunner tests;
  std::cout << "===== GeoRoute Controlled Graph Tests =====" << std::endl;

  Graph graph(20);
  buildControlledGraph(graph);
  tests.check(graph.getLocationCount() == 9,
              "Controlled graph contains all test locations");

  testDistanceAndTimeObjectives(tests, graph);
  testOneWayRestriction(tests, graph);
  testBlockedRoadAndAlternate(tests, graph);
  testCongestion(tests, graph);
  testNoPathAndSameLocation(tests, graph);
  testEqualCostRoutes(tests, graph);
  testAStarAgreement(tests, graph);
  testTraversals(tests, graph);

  return tests.finish();
}
