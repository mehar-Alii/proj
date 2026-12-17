#ifndef GEOROUTE_CSV_LOADER_H
#define GEOROUTE_CSV_LOADER_H

#include "Graph.h"
#include <cstdlib>
#include <cerrno>
#include <cmath>
#include <climits>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iostream>

class CSVLoader
{
public:
  static bool loadLocations(const char * fileName, Graph & graph,
                            std::ostream & out = std::cerr)
  {
    std::ifstream file(fileName);
    if(!file.is_open())
      {
        out << "Cannot open locations file: " << fileName << std::endl;
        return false;
      }

    char line[2048];
    if(!file.getline(line, 2048) ||
       !headerMatches(line, "id,name,latitude,longitude", 4))
      {
        out << "Invalid locations CSV header." << std::endl;
        return false;
      }
    int lineNumber = 1;
    bool successful = true;
    while(file.getline(line, 2048))
      {
        lineNumber++;
        if(line[0] == '\0')
          {
            continue;
          }
        char fields[4][512];
        int fieldCount = splitCSVLine(line, fields, 4);
        if(fieldCount != 4)
          {
            out << "Invalid locations row at line " << lineNumber << std::endl;
            successful = false;
            continue;
          }

        trimFields(fields, fieldCount);

        Location location;
        if(!parseInteger(fields[0], location.id) || location.id <= 0 ||
           !parseDouble(fields[2], location.latitude) ||
           !parseDouble(fields[3], location.longitude) ||
           location.latitude < -90.0 || location.latitude > 90.0 ||
           location.longitude < -180.0 || location.longitude > 180.0)
          {
            out << "Invalid locations values at line " << lineNumber
                << std::endl;
            successful = false;
            continue;
          }
        copyText(location.name, fields[1], GEOROUTE_NAME_LENGTH);
        if(!graph.addLocation(location))
          {
            out << "Could not add location at line " << lineNumber
                << ": duplicate ID or capacity exceeded" << std::endl;
            successful = false;
          }
      }
    return successful;
  }

  static bool loadRoads(const char * fileName, Graph & graph,
                        std::ostream & out = std::cerr)
  {
    std::ifstream file(fileName);
    if(!file.is_open())
      {
        out << "Cannot open roads file: " << fileName << std::endl;
        return false;
      }

    char line[4096];
    if(!file.getline(line, 4096) ||
       !headerMatches(line,
         "road_id,from_id,to_id,distance_m,base_time_s,road_type,road_name,one_way",
         8))
      {
        out << "Invalid roads CSV header." << std::endl;
        return false;
      }
    int lineNumber = 1;
    bool successful = true;
    while(file.getline(line, 4096))
      {
        lineNumber++;
        if(line[0] == '\0')
          {
            continue;
          }
        char fields[8][512];
        int fieldCount = splitCSVLine(line, fields, 8);
        if(fieldCount != 8)
          {
            out << "Invalid roads row at line " << lineNumber << std::endl;
            successful = false;
            continue;
          }

        trimFields(fields, fieldCount);

        Road road;
        if(!parseInteger(fields[0], road.roadId) || road.roadId <= 0 ||
           !parseInteger(fields[1], road.fromId) || road.fromId <= 0 ||
           !parseInteger(fields[2], road.toId) || road.toId <= 0 ||
           !parseDouble(fields[3], road.distanceM) ||
           !parseDouble(fields[4], road.baseTimeS) ||
           road.distanceM < 0.0 || road.baseTimeS < 0.0 ||
           (std::strcmp(fields[7], "yes") != 0 &&
            std::strcmp(fields[7], "no") != 0))
          {
            out << "Invalid roads values at line " << lineNumber
                << std::endl;
            successful = false;
            continue;
          }
        copyText(road.roadType, fields[5], GEOROUTE_TYPE_LENGTH);
        copyText(road.roadName, fields[6], GEOROUTE_NAME_LENGTH);
        road.oneWay = std::strcmp(fields[7], "yes") == 0;
        road.status = ROAD_OPEN;
        road.congestionMultiplier = 1.0;

        if(!graph.addRoad(road))
          {
            out << "Could not add road at line " << lineNumber
                << ": invalid values or unknown endpoint" << std::endl;
            successful = false;
          }
      }
    if(!graph.validateUndirectedRoads(out))
      {
        successful = false;
      }
    return successful;
  }

private:
  static bool parseInteger(const char * text, int & value)
  {
    if(text == nullptr || text[0] == '\0')
      {
        return false;
      }
    errno = 0;
    char * end = nullptr;
    long parsed = std::strtol(text, &end, 10);
    if(end == text || *end != '\0' || errno == ERANGE ||
       parsed < INT_MIN || parsed > INT_MAX)
      {
        return false;
      }
    value = static_cast<int>(parsed);
    return true;
  }

  static bool parseDouble(const char * text, double & value)
  {
    if(text == nullptr || text[0] == '\0')
      {
        return false;
      }
    errno = 0;
    char * end = nullptr;
    value = std::strtod(text, &end);
    return end != text && *end == '\0' && errno != ERANGE &&
      std::isfinite(value);
  }

  static void trimField(char * field)
  {
    int length = static_cast<int>(std::strlen(field));
    int first = 0;
    while(first < length &&
          std::isspace(static_cast<unsigned char>(field[first])))
      {
        first++;
      }
    int last = length - 1;
    while(last >= first &&
          std::isspace(static_cast<unsigned char>(field[last])))
      {
        last--;
      }
    int output = 0;
    for(int i = first; i <= last; i++)
      {
        field[output++] = field[i];
      }
    field[output] = '\0';
  }

  static void trimFields(char fields[][512], int fieldCount)
  {
    for(int i = 0; i < fieldCount; i++)
      {
        trimField(fields[i]);
      }
  }

  static bool headerMatches(char * line, const char * expected,
                            int expectedFields)
  {
    char fields[8][512];
    int fieldCount = splitCSVLine(line, fields, expectedFields);
    if(fieldCount != expectedFields)
      {
        return false;
      }
    trimFields(fields, fieldCount);
    char expectedCopy[512];
    copyText(expectedCopy, expected, 512);
    char expectedFieldsArray[8][512];
    int expectedCount = splitCSVLine(expectedCopy, expectedFieldsArray,
                                     expectedFields);
    if(expectedCount != expectedFields)
      {
        return false;
      }
    for(int i = 0; i < expectedFields; i++)
      {
        if(std::strcmp(fields[i], expectedFieldsArray[i]) != 0)
          {
            return false;
          }
      }
    return true;
  }

  static void copyText(char * destination, const char * source, int capacity)
  {
    int length = 0;
    while(source[length] != '\0' && length < capacity - 1)
      {
        length++;
      }
    std::memcpy(destination, source, length);
    destination[length] = '\0';
  }

  static int splitCSVLine(const char * line, char fields[][512], int maxFields)
  {
    int field = 0;
    int position = 0;
    bool insideQuotes = false;

    for(int i = 0; ; i++)
      {
        char current = line[i];
        if(current == '"')
          {
            if(insideQuotes && line[i + 1] == '"')
              {
                if(field >= maxFields || position >= 511)
                  {
                    return -1;
                  }
                fields[field][position++] = '"';
                i++;
              }
            else
              {
                insideQuotes = !insideQuotes;
              }
          }
        else if((current == ',' && !insideQuotes) || current == '\0')
          {
            if(insideQuotes)
              {
                return -1;
              }
            if(field >= maxFields)
              {
                return -1;
              }
            fields[field][position] = '\0';
            field++;
            position = 0;
            if(current == '\0')
              {
                break;
              }
          }
        else
          {
            if(field >= maxFields || position >= 511)
              {
                return -1;
              }
            fields[field][position++] = current;
          }
      }
    return field;
  }
};

#endif
