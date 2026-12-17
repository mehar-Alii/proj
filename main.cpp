#include "headers/GeoRoute.h"
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

const int UCP_MAIN_GATE_ID = 712;

int countDirectedRoads(const Graph & graph)
{
  int total = 0;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      total += graph.getAdjacencyAtIndex(i).size();
    }
  return total;
}

void clearInputLine()
{
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

char lowerCharacter(char value)
{
  return static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
}

bool equalsIgnoreCase(const char * first, const char * second)
{
  if(first == nullptr || second == nullptr)
    {
      return false;
    }
  int i = 0;
  while(first[i] != '\0' && second[i] != '\0')
    {
      if(lowerCharacter(first[i]) != lowerCharacter(second[i]))
        {
          return false;
        }
      i++;
    }
  return first[i] == '\0' && second[i] == '\0';
}

bool containsIgnoreCase(const char * text, const char * query)
{
  if(text == nullptr || query == nullptr || query[0] == '\0')
    {
      return false;
    }
  int textLength = static_cast<int>(std::strlen(text));
  int queryLength = static_cast<int>(std::strlen(query));
  if(queryLength > textLength)
    {
      return false;
    }
  for(int start = 0; start <= textLength - queryLength; start++)
    {
      bool matched = true;
      for(int offset = 0; offset < queryLength; offset++)
        {
          if(lowerCharacter(text[start + offset]) !=
             lowerCharacter(query[offset]))
            {
              matched = false;
              break;
            }
        }
      if(matched)
        {
          return true;
        }
    }
  return false;
}

void trimInput(char * input)
{
  int length = static_cast<int>(std::strlen(input));
  int first = 0;
  while(first < length &&
        std::isspace(static_cast<unsigned char>(input[first])))
    {
      first++;
    }
  int last = length - 1;
  while(last >= first &&
        std::isspace(static_cast<unsigned char>(input[last])))
    {
      last--;
    }
  int outputIndex = 0;
  for(int i = first; i <= last; i++)
    {
      input[outputIndex++] = input[i];
    }
  input[outputIndex] = '\0';
}

const char * costModeName(CostMode mode)
{
  if(mode == DISTANCE_COST)
    {
      return "minimum distance";
    }
  if(mode == BASE_TIME_COST)
    {
      return "minimum base time";
    }
  return "minimum simulated time";
}

void printLocation(const Graph & graph, int locationId)
{
  int index = graph.indexOfLocationId(locationId);
  if(index < 0)
    {
      std::cout << locationId;
      return;
    }
  const Location & location = graph.getLocationAtIndex(index);
  std::cout << location.name << " [" << location.id << "]";
}

void printLocationDetails(const Location & location)
{
  std::cout << location.name << " [" << location.id << "]"
            << " | latitude: " << location.latitude
            << " | longitude: " << location.longitude << std::endl;
}

int printLocationMatches(const Graph & graph, const char * query)
{
  int matchCount = 0;
  int firstMatchId = -1;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const Location & location = graph.getLocationAtIndex(i);
      if(containsIgnoreCase(location.name, query))
        {
          if(matchCount == 0)
            {
              firstMatchId = location.id;
            }
          matchCount++;
          std::cout << "  ";
          printLocationDetails(location);
        }
    }
  if(matchCount == 1)
    {
      return firstMatchId;
    }
  return matchCount == 0 ? -1 : -matchCount;
}

void searchLocations(const Graph & graph)
{
  clearInputLine();
  char query[GEOROUTE_NAME_LENGTH];
  std::cout << "Enter a location name or part of a name: ";
  std::cin.getline(query, GEOROUTE_NAME_LENGTH);
  trimInput(query);
  if(query[0] == '\0')
    {
      std::cout << "Search text cannot be empty." << std::endl;
      return;
    }

  int exactId = graph.findLocationIdByName(query);
  if(exactId >= 0)
    {
      std::cout << "Exact match:" << std::endl;
      printLocationDetails(
        graph.getLocationAtIndex(graph.indexOfLocationId(exactId)));
      return;
    }

  int caseInsensitiveExactId = -1;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const Location & location = graph.getLocationAtIndex(i);
      if(equalsIgnoreCase(location.name, query))
        {
          caseInsensitiveExactId = location.id;
          break;
        }
    }
  if(caseInsensitiveExactId >= 0)
    {
      std::cout << "Exact match:" << std::endl;
      printLocationDetails(graph.getLocationAtIndex(
        graph.indexOfLocationId(caseInsensitiveExactId)));
      return;
    }

  std::cout << "Matching locations:" << std::endl;
  int result = printLocationMatches(graph, query);
  if(result == -1)
    {
      std::cout << "No matching locations found." << std::endl;
    }
  else if(result < -1)
    {
      std::cout << "Use one of the displayed IDs for routing." << std::endl;
    }
}

int readLocationIdentifier(const Graph & graph, const char * prompt)
{
  char input[GEOROUTE_NAME_LENGTH];
  std::cout << prompt;
  std::cin.getline(input, GEOROUTE_NAME_LENGTH);
  trimInput(input);
  if(input[0] == '\0')
    {
      std::cout << "Location input cannot be empty." << std::endl;
      return -1;
    }

  char * endPointer = nullptr;
  long numericId = std::strtol(input, &endPointer, 10);
  if(endPointer != input && *endPointer == '\0')
    {
      int id = static_cast<int>(numericId);
      if(graph.indexOfLocationId(id) >= 0)
        {
          return id;
        }
      std::cout << "No location exists with ID " << id << "." << std::endl;
      return -1;
    }

  int exactId = graph.findLocationIdByName(input);
  if(exactId >= 0)
    {
      return exactId;
    }

  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const Location & location = graph.getLocationAtIndex(i);
      if(equalsIgnoreCase(location.name, input))
        {
          return location.id;
        }
    }

  std::cout << "No exact match. Matching locations:" << std::endl;
  int result = printLocationMatches(graph, input);
  if(result >= 0)
    {
      std::cout << "Using the only matching location." << std::endl;
      return result;
    }
  if(result < -1)
    {
      std::cout << "Multiple matches found. Please use a numeric ID."
                << std::endl;
    }
  else
    {
      std::cout << "No matching location found." << std::endl;
    }
  return -1;
}

bool readRouteRequest(const Graph & graph, int & startId, int & destinationId)
{
  clearInputLine();
  startId = readLocationIdentifier(
    graph, "Start location name or ID (712 is UCP Main Gate): ");
  if(startId < 0)
    {
      return false;
    }
  destinationId = readLocationIdentifier(
    graph, "Destination location name or ID: ");
  return destinationId >= 0;
}

void printRoute(const Graph & graph, const RouteResult & result)
{
  for(int i = 0; i < result.pathCount; i++)
    {
      printLocation(graph, result.locationIds[i]);
      if(i + 1 < result.pathCount)
        {
          std::cout << " -> ";
        }
    }
  std::cout << std::endl;
}

void printRouteResult(const char * algorithm, const char * objective,
                      const Graph & graph, const RouteResult & result)
{
  std::cout << "\n" << algorithm << " (" << objective << ")" << std::endl;
  if(!result.found)
    {
      std::cout << "No route was found." << std::endl;
      return;
    }
  std::cout << "Route: ";
  printRoute(graph, result);
  std::cout << "Cost: " << result.totalCost << std::endl;
  std::cout << "Distance: " << result.totalDistanceM << " m" << std::endl;
  std::cout << "Estimated time: " << result.totalTimeS << " s" << std::endl;
  std::cout << "Vertices expanded: " << result.verticesExpanded << std::endl;
}

CostMode readCostMode()
{
  int choice;
  std::cout << "1. Minimum distance\n"
            << "2. Minimum base time\n"
            << "3. Minimum simulated time\n"
            << "Select objective: ";
  std::cin >> choice;
  if(choice == 1)
    {
      return DISTANCE_COST;
    }
  if(choice == 3)
    {
      return SIMULATED_TIME_COST;
    }
  return BASE_TIME_COST;
}

void runDijkstra(Graph & graph, int startId, int destinationId,
                 CostMode mode)
{
  RouteResult result;
  RoutingAlgorithms::dijkstra(graph, startId, destinationId, mode, result);
  printRouteResult("Dijkstra", costModeName(mode), graph, result);
}

void runAStar(Graph & graph, int startId, int destinationId, CostMode mode)
{
  RouteResult result;
  RoutingAlgorithms::aStar(graph, startId, destinationId, mode, result);
  printRouteResult("A*", costModeName(mode), graph, result);
}

void compareAlgorithms(Graph & graph, int startId, int destinationId,
                       CostMode mode)
{
  RouteResult dijkstraResult;
  RouteResult aStarResult;
  RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, mode, dijkstraResult);
  RoutingAlgorithms::aStar(
    graph, startId, destinationId, mode, aStarResult);

  printRouteResult("Dijkstra", costModeName(mode), graph, dijkstraResult);
  printRouteResult("A*", costModeName(mode), graph, aStarResult);

  if(dijkstraResult.found && aStarResult.found)
    {
      double difference = dijkstraResult.totalCost - aStarResult.totalCost;
      if(difference < 0.0)
        {
          difference = -difference;
        }
      std::cout << "Optimal-cost difference: " << difference << std::endl;
      if(difference < 0.000001)
        {
          std::cout << "PASS: Dijkstra and A* have matching costs." << std::endl;
        }
      else
        {
          std::cout << "CHECK: the algorithm costs do not match." << std::endl;
        }
    }
}

void runTraversal(Graph & graph, int startId, int destinationId, bool useBFS)
{
  RouteResult result;
  if(useBFS)
    {
      RoutingAlgorithms::bfs(graph, startId, destinationId, result);
      printRouteResult("BFS", "fewest edges", graph, result);
    }
  else
    {
      RoutingAlgorithms::dfs(graph, startId, destinationId, result);
      printRouteResult("DFS", "depth-first traversal", graph, result);
    }
}

void showStatistics(const Graph & graph)
{
  int openRoads = 0;
  int congestedRoads = 0;
  int blockedRoads = 0;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const RoadNode * current = graph.getAdjacencyAtIndex(i).getFirst();
      while(current != nullptr)
        {
          if(current->data.status == ROAD_CONGESTED)
            {
              congestedRoads++;
            }
          else if(current->data.status == ROAD_BLOCKED)
            {
              blockedRoads++;
            }
          else
            {
              openRoads++;
            }
          current = current->next;
        }
    }
  std::cout << "\nGraph statistics" << std::endl;
  std::cout << "Locations: " << graph.getLocationCount() << std::endl;
  std::cout << "Directed roads: " << countDirectedRoads(graph) << std::endl;
  std::cout << "Open roads: " << openRoads << std::endl;
  std::cout << "Congested roads: " << congestedRoads << std::endl;
  std::cout << "Blocked roads: " << blockedRoads << std::endl;
  std::cout << "Maximum modeled speed: "
            << graph.getMaximumModeledSpeedKmh() << " km/h" << std::endl;
  std::cout << "UCP Main Gate: ";
  printLocation(graph, UCP_MAIN_GATE_ID);
  std::cout << std::endl;
}

const char * roadStatusName(RoadStatus status)
{
  if(status == ROAD_CONGESTED)
    {
      return "congested";
    }
  if(status == ROAD_BLOCKED)
    {
      return "blocked";
    }
  return "open";
}

void inspectRoad(const Graph & graph)
{
  int roadId;
  std::cout << "Road ID: ";
  std::cin >> roadId;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const RoadNode * current = graph.getAdjacencyAtIndex(i).getFirst();
      while(current != nullptr)
        {
          if(current->data.roadId == roadId)
            {
              const Road & road = current->data;
              std::cout << "\nRoad details" << std::endl;
              std::cout << "Road ID: " << road.roadId << std::endl;
              std::cout << "From: ";
              printLocation(graph, road.fromId);
              std::cout << std::endl;
              std::cout << "To: ";
              printLocation(graph, road.toId);
              std::cout << std::endl;
              std::cout << "Road name: " << road.roadName << std::endl;
              std::cout << "Road type: " << road.roadType << std::endl;
              std::cout << "Distance: " << road.distanceM << " m" << std::endl;
              std::cout << "Base time: " << road.baseTimeS << " s" << std::endl;
              std::cout << "One-way: " << (road.oneWay ? "yes" : "no")
                        << std::endl;
              std::cout << "Status: " << roadStatusName(road.status)
                        << std::endl;
              if(road.status == ROAD_CONGESTED)
                {
                  std::cout << "Congestion multiplier: "
                            << road.congestionMultiplier << std::endl;
                }
              return;
            }
          current = current->next;
        }
    }
  std::cout << "Road ID not found." << std::endl;
}

void updateRoadStatus(Graph & graph)
{
  int roadId;
  int statusChoice;
  std::cout << "Road ID: ";
  std::cin >> roadId;
  std::cout << "1. Open\n2. Congested\n3. Blocked\nSelect status: ";
  std::cin >> statusChoice;

  bool updated = false;
  if(statusChoice == 2)
    {
      double multiplier;
      std::cout << "Congestion multiplier (for example 1.5): ";
      std::cin >> multiplier;
      if(multiplier < 1.0)
        {
          multiplier = 1.0;
        }
      updated = graph.setRoadStatus(roadId, ROAD_CONGESTED, multiplier);
    }
  else if(statusChoice == 3)
    {
      updated = graph.setRoadStatus(roadId, ROAD_BLOCKED);
    }
  else
    {
      updated = graph.setRoadStatus(roadId, ROAD_OPEN);
    }

  std::cout << (updated ? "Road status updated." : "Road ID not found.")
            << std::endl;
}

void printMenu()
{
  std::cout << "\n===== GeoRoute DSA Console =====\n"
            << "1. Show graph statistics\n"
            << "2. Search locations\n"
            << "3. Run Dijkstra\n"
            << "4. Run A*\n"
            << "5. Compare Dijkstra and A*\n"
            << "6. Run BFS\n"
            << "7. Run DFS\n"
            << "8. Change road status\n"
            << "9. Reset all road statuses\n"
            << "10. Inspect road by ID\n"
            << "0. Exit\n"
            << "Select option: ";
}

int main(int argc, char ** argv)
{
  const char * locationsFile = "data/locations.csv";
  const char * roadsFile = "data/roads.csv";
  if(argc >= 3)
    {
      locationsFile = argv[1];
      roadsFile = argv[2];
    }

  Graph graph(1000);
  bool locationsLoaded = CSVLoader::loadLocations(locationsFile, graph);
  bool roadsLoaded = CSVLoader::loadRoads(roadsFile, graph);
  if(!locationsLoaded || !roadsLoaded)
    {
      std::cout << "Dataset loading failed. Program stopped." << std::endl;
      return 1;
    }

  std::cout << "GeoRoute dataset loaded successfully." << std::endl;
  showStatistics(graph);

  int option = -1;
  while(option != 0)
    {
      printMenu();
      std::cin >> option;
      if(!std::cin)
        {
          std::cin.clear();
          std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
          std::cout << "Invalid input." << std::endl;
          option = -1;
          continue;
        }

      if(option == 1)
        {
          showStatistics(graph);
        }
      else if(option == 2)
        {
          searchLocations(graph);
        }
      else if(option >= 3 && option <= 6)
        {
          int startId;
          int destinationId;
          if(!readRouteRequest(graph, startId, destinationId))
            {
              continue;
            }

          if(option == 3)
            {
              runDijkstra(graph, startId, destinationId, readCostMode());
            }
          else if(option == 4)
            {
              runAStar(graph, startId, destinationId, readCostMode());
            }
          else if(option == 5)
            {
              compareAlgorithms(graph, startId, destinationId, readCostMode());
            }
          else if(option == 6)
            {
              runTraversal(graph, startId, destinationId, true);
            }
          else
            {
              runTraversal(graph, startId, destinationId, false);
            }
        }
      else if(option == 8)
        {
          updateRoadStatus(graph);
        }
      else if(option == 9)
        {
          graph.resetRoadStatuses();
          std::cout << "All road statuses reset to open." << std::endl;
        }
      else if(option == 10)
        {
          inspectRoad(graph);
        }
      else if(option != 0)
        {
          std::cout << "Unknown option." << std::endl;
        }
    }

  std::cout << "GeoRoute closed." << std::endl;
  return 0;
}
