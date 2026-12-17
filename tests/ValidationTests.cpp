#include "../headers/GeoRoute.h"
#include <cstdio>
#include <fstream>
#include <iostream>

class ValidationTestRunner
{
public:
  ValidationTestRunner(): passed(0), failed(0) {}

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
    std::cout << "\nValidation test summary" << std::endl;
    std::cout << "Passed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
  }

private:
  int passed;
  int failed;
};

const char * locationsFile = "tests/.validation_locations.csv";
const char * roadsFile = "tests/.validation_roads.csv";

void writeLocations(const char * row)
{
  std::ofstream file(locationsFile);
  file << "id,name,latitude,longitude\n" << row << "\n";
}

void writeRoads(const char * rows)
{
  std::ofstream file(roadsFile);
  file << "road_id,from_id,to_id,distance_m,base_time_s,road_type,road_name,one_way\n"
       << rows << "\n";
}

void testMalformedLocations(ValidationTestRunner & tests)
{
  writeLocations("bad,Location,31.44,74.26");
  Graph graph(4);
  tests.check(!CSVLoader::loadLocations(locationsFile, graph),
              "CSV loader rejects malformed location numbers");
}

void testMalformedRoads(ValidationTestRunner & tests)
{
  writeLocations("1,Start,31.44,74.26\n2,End,31.45,74.27");
  writeRoads("1,1,2,100,10,tertiary,Road,maybe");
  Graph graph(4);
  bool locationsLoaded = CSVLoader::loadLocations(locationsFile, graph);
  bool roadsLoaded = CSVLoader::loadRoads(roadsFile, graph);
  tests.check(locationsLoaded && !roadsLoaded,
              "CSV loader rejects invalid one-way values");
}

void testDuplicateRoadIds(ValidationTestRunner & tests)
{
  writeLocations("1,Start,31.44,74.26\n2,End,31.45,74.27");
  writeRoads("1,1,2,100,10,tertiary,Road,yes\n"
             "1,2,1,100,10,tertiary,Reverse,yes");
  Graph graph(4);
  bool locationsLoaded = CSVLoader::loadLocations(locationsFile, graph);
  bool roadsLoaded = CSVLoader::loadRoads(roadsFile, graph);
  tests.check(locationsLoaded && !roadsLoaded,
              "CSV loader rejects duplicate road IDs");
}

void testMissingReverseRoad(ValidationTestRunner & tests)
{
  writeLocations("1,Start,31.44,74.26\n2,End,31.45,74.27");
  writeRoads("1,1,2,100,10,tertiary,Road,no");
  Graph graph(4);
  bool locationsLoaded = CSVLoader::loadLocations(locationsFile, graph);
  bool roadsLoaded = CSVLoader::loadRoads(roadsFile, graph);
  tests.check(locationsLoaded && !roadsLoaded,
              "CSV loader rejects an undirected road without a reverse row");
}

int main()
{
  ValidationTestRunner tests;
  std::cout << "===== GeoRoute Validation Tests =====" << std::endl;
  testMalformedLocations(tests);
  testMalformedRoads(tests);
  testDuplicateRoadIds(tests);
  testMissingReverseRoad(tests);
  std::remove(locationsFile);
  std::remove(roadsFile);
  return tests.finish();
}
