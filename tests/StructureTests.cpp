#include "../headers/GeoRoute.h"
#include <iostream>

class StructureTestRunner
{
public:
  StructureTestRunner(): passed(0), failed(0) {}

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
    std::cout << "\nStructure test summary" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
  }

private:
  int passed;
  int failed;
};

Road makeRoad(int roadId, int fromId, int toId, double distanceM)
{
  Road road;
  road.roadId = roadId;
  road.fromId = fromId;
  road.toId = toId;
  road.distanceM = distanceM;
  road.baseTimeS = distanceM / 10.0;
  std::strncpy(road.roadType, "tertiary", GEOROUTE_TYPE_LENGTH - 1);
  std::strncpy(road.roadName, "Test Road", GEOROUTE_NAME_LENGTH - 1);
  road.oneWay = false;
  road.status = ROAD_OPEN;
  road.congestionMultiplier = 1.0;
  return road;
}

void testDynamicArray(StructureTestRunner & tests)
{
  DynamicArray<int> values(2);
  for(int i = 1; i <= 5; i++)
    {
      values.pushBack(i * 10);
    }

  tests.check(values.size() == 5, "DynamicArray grows and tracks size");
  tests.check(values[0] == 10 && values[4] == 50,
              "DynamicArray stores indexed values");

  int removed = 0;
  values.popBack(removed);
  tests.check(removed == 50 && values.size() == 4,
              "DynamicArray removes the last value");
}

void testRoadLinkedList(StructureTestRunner & tests)
{
  RoadLinkedList roads;
  roads.insertAtLast(makeRoad(1, 1, 2, 100.0));
  roads.insertAtLast(makeRoad(2, 1, 3, 200.0));

  tests.check(roads.size() == 2, "RoadLinkedList stores adjacency entries");
  tests.check(roads.getFirst() != nullptr &&
              roads.getFirst()->data.toId == 2,
              "RoadLinkedList preserves insertion order");
  tests.check(roads.updateStatus(2, ROAD_BLOCKED),
              "RoadLinkedList updates a road status");
  tests.check(roads.getFirst()->next->data.status == ROAD_BLOCKED,
              "RoadLinkedList stores the updated status");
}

void testMinHeap(StructureTestRunner & tests)
{
  MinHeap heap(5);
  heap.insertOrUpdate(1, 40.0);
  heap.insertOrUpdate(2, 10.0);
  heap.insertOrUpdate(3, 30.0);
  heap.insertOrUpdate(1, 5.0);

  HeapItem item;
  heap.extractMin(item);
  tests.check(item.vertexIndex == 1 && item.priority == 5.0,
              "MinHeap updates and extracts the minimum");
  heap.extractMin(item);
  tests.check(item.vertexIndex == 2 && item.priority == 10.0,
              "MinHeap maintains heap order after extraction");
  tests.check(heap.size() == 1, "MinHeap tracks remaining items");
}

void testHashTables(StructureTestRunner & tests)
{
  IntHashTable integerTable(7);
  integerTable.insert(712, 45);
  integerTable.insert(286, 12);
  int value = -1;
  tests.check(integerTable.find(712, value) && value == 45,
              "IntHashTable finds an inserted key");
  integerTable.insert(712, 99);
  tests.check(integerTable.find(712, value) && value == 99,
              "IntHashTable updates an existing key");
  tests.check(!integerTable.find(999, value),
              "IntHashTable rejects a missing key");

  StringHashTable stringTable(7);
  stringTable.insert("UCP Main Gate", 712);
  tests.check(stringTable.find("UCP Main Gate", value) && value == 712,
              "StringHashTable finds a location name");
}

void testRouteStack(StructureTestRunner & tests)
{
  RouteStack stack(3);
  stack.push(10);
  stack.push(20);
  stack.push(30);
  int value = -1;
  stack.pop(value);
  bool correctOrder = value == 30;
  stack.pop(value);
  correctOrder = correctOrder && value == 20;
  stack.pop(value);
  correctOrder = correctOrder && value == 10;
  tests.check(correctOrder && stack.isEmpty(),
              "RouteStack follows LIFO order");
}

void testTraversalQueue(StructureTestRunner & tests)
{
  TraversalQueue queue(3);
  queue.enqueue(10);
  queue.enqueue(20);
  queue.enqueue(30);
  int value = -1;
  queue.dequeue(value);
  bool correctOrder = value == 10;
  queue.dequeue(value);
  correctOrder = correctOrder && value == 20;
  queue.enqueue(40);
  queue.dequeue(value);
  correctOrder = correctOrder && value == 30;
  queue.dequeue(value);
  correctOrder = correctOrder && value == 40;
  tests.check(correctOrder && queue.isEmpty(),
              "TraversalQueue follows FIFO and circular behavior");
}

void addLocation(Graph & graph, int id, const char * name)
{
  Location location;
  location.id = id;
  std::strncpy(location.name, name, GEOROUTE_NAME_LENGTH - 1);
  location.name[GEOROUTE_NAME_LENGTH - 1] = '\0';
  location.latitude = 31.44 + id * 0.0001;
  location.longitude = 74.26 + id * 0.0001;
  graph.addLocation(location);
}

void testGraphValidation(StructureTestRunner & tests)
{
  Graph graph(3);
  addLocation(graph, 1, "A");
  addLocation(graph, 2, "B");

  Road forward = makeRoad(10, 1, 2, 100.0);
  forward.oneWay = false;
  tests.check(graph.addRoad(forward),
              "Graph accepts a valid road");
  tests.check(!graph.addRoad(forward),
              "Graph rejects duplicate road IDs");
  tests.check(!graph.validateUndirectedRoads(),
              "Graph detects a missing reverse road");

  Road reverse = makeRoad(11, 2, 1, 100.0);
  reverse.oneWay = false;
  tests.check(graph.addRoad(reverse),
              "Graph accepts the reverse road");
  tests.check(graph.validateUndirectedRoads(),
              "Graph validates an undirected road pair");
}

int main()
{
  StructureTestRunner tests;
  std::cout << "===== GeoRoute Structure Tests =====" << std::endl;

  testDynamicArray(tests);
  testRoadLinkedList(tests);
  testMinHeap(tests);
  testHashTables(tests);
  testRouteStack(tests);
  testTraversalQueue(tests);
  testGraphValidation(tests);

  return tests.finish();
}
