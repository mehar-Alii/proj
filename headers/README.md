# GeoRoute C++ header set

These headers follow the lab-manual style: classes are defined in headers,
custom structures use raw arrays or linked nodes, and no STL containers are
used.

## Headers

- `GeoRouteTypes.h`: `Location`, `Road`, cost modes, road status, and route result.
- `DynamicArray.h`: custom template dynamic array.
- `RoadLinkedList.h`: adjacency-list nodes and linked lists for outgoing roads.
- `HashTable.h`: custom integer and string hash tables.
- `MinHeap.h`: binary min-heap for Dijkstra and A*.
- `RouteStack.h`: stack for route reconstruction and DFS.
- `TraversalQueue.h`: circular queue for BFS.
- `Graph.h`: locations, adjacency lists, CSV IDs, costs, and road-status updates.
- `CSVLoader.h`: loads `locations.csv` and `roads.csv` without STL containers.
- `RoutingAlgorithms.h`: Dijkstra, A*, BFS, and DFS.
- `GeoRoute.h`: one include for the complete project header set.

## Minimal usage

```cpp
#include "headers/GeoRoute.h"

int main()
{
  Graph graph(1000);
  CSVLoader::loadLocations("data/locations.csv", graph);
  CSVLoader::loadRoads("data/roads.csv", graph);

  RouteResult result;
  RoutingAlgorithms::dijkstra(
    graph, 712, 286, DISTANCE_COST, result);
}
```

The current dataset uses location ID `712` for UCP Main Gate. Road statuses
start as open. Use `graph.setRoadStatus(roadId, ROAD_BLOCKED)` or
`graph.setRoadStatus(roadId, ROAD_CONGESTED, 1.5)` before a simulated-time
search. Road IDs are unique, and every `one_way=no` CSV row must have a
matching reverse directed row; the CSV loader validates both rules.

Build and test instructions are in the project-level `README.md`.
