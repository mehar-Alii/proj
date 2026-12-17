#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
#else
#error "This first local server implementation targets Windows Winsock."
#endif

#include "../headers/GeoRoute.h"
#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

const int SERVER_PORT = 8080;
const int SERVER_BUFFER_SIZE = 65536;

struct HttpRequest
{
  std::string method;
  std::string path;
  std::string body;
};

std::string jsonEscape(const char * value)
{
  std::string result;
  if(value == nullptr)
    {
      return result;
    }
  for(int i = 0; value[i] != '\0'; i++)
    {
      char character = value[i];
      if(character == '"') result += "\\\"";
      else if(character == '\\') result += "\\\\";
      else if(character == '\n') result += "\\n";
      else if(character == '\r') result += "\\r";
      else if(character == '\t') result += "\\t";
      else result += character;
    }
  return result;
}

std::string urlDecode(const std::string & input)
{
  std::string result;
  for(std::size_t i = 0; i < input.size(); i++)
    {
      if(input[i] == '+' )
        {
          result += ' ';
        }
      else if(input[i] == '%' && i + 2 < input.size())
        {
          char hex[3] = {input[i + 1], input[i + 2], '\0'};
          result += static_cast<char>(std::strtol(hex, nullptr, 16));
          i += 2;
        }
      else
        {
          result += input[i];
        }
    }
  return result;
}

char lowerCharacter(char value)
{
  if(value >= 'A' && value <= 'Z')
    {
      return static_cast<char>(value - 'A' + 'a');
    }
  return value;
}

bool containsIgnoreCase(const char * text, const std::string & query)
{
  if(text == nullptr || query.empty())
    {
      return false;
    }
  std::size_t textLength = std::strlen(text);
  if(query.size() > textLength)
    {
      return false;
    }
  for(std::size_t start = 0; start <= textLength - query.size(); start++)
    {
      bool match = true;
      for(std::size_t offset = 0; offset < query.size(); offset++)
        {
          if(lowerCharacter(text[start + offset]) !=
             lowerCharacter(query[offset]))
            {
              match = false;
              break;
            }
        }
      if(match)
        {
          return true;
        }
    }
  return false;
}

bool sendAll(SOCKET client, const std::string & content)
{
  std::size_t sent = 0;
  while(sent < content.size())
    {
      int result = send(client, content.c_str() + sent,
                        static_cast<int>(content.size() - sent), 0);
      if(result == SOCKET_ERROR)
        {
          return false;
        }
      sent += result;
    }
  return true;
}

std::string statusText(int statusCode)
{
  if(statusCode == 200) return "OK";
  if(statusCode == 201) return "Created";
  if(statusCode == 400) return "Bad Request";
  if(statusCode == 404) return "Not Found";
  if(statusCode == 405) return "Method Not Allowed";
  return "Internal Server Error";
}

void sendResponse(SOCKET client, int statusCode, const char * contentType,
                  const std::string & body)
{
  std::ostringstream response;
  response << "HTTP/1.1 " << statusCode << " " << statusText(statusCode)
           << "\r\n"
           << "Content-Type: " << contentType << "\r\n"
           << "Content-Length: " << body.size() << "\r\n"
           << "Access-Control-Allow-Origin: *\r\n"
           << "Access-Control-Allow-Headers: Content-Type\r\n"
           << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
           << "Connection: close\r\n\r\n"
           << body;
  sendAll(client, response.str());
}

bool receiveRequest(SOCKET client, HttpRequest & request)
{
  std::string raw;
  char buffer[8192];
  std::size_t headerEnd = std::string::npos;
  while((headerEnd = raw.find("\r\n\r\n")) == std::string::npos)
    {
      int received = recv(client, buffer, sizeof(buffer), 0);
      if(received <= 0 || raw.size() > SERVER_BUFFER_SIZE)
        {
          return false;
        }
      raw.append(buffer, received);
    }

  std::string header = raw.substr(0, headerEnd);
  std::istringstream firstLine(header);
  firstLine >> request.method >> request.path;
  if(request.method.empty() || request.path.empty())
    {
      return false;
    }

  std::size_t contentLengthPosition = header.find("Content-Length:");
  int contentLength = 0;
  if(contentLengthPosition != std::string::npos)
    {
      contentLengthPosition += 15;
      while(contentLengthPosition < header.size() &&
            (header[contentLengthPosition] == ' ' ||
             header[contentLengthPosition] == '\t'))
        {
          contentLengthPosition++;
        }
      contentLength = std::atoi(header.c_str() + contentLengthPosition);
    }

  request.body = raw.substr(headerEnd + 4);
  while(static_cast<int>(request.body.size()) < contentLength)
    {
      int received = recv(client, buffer, sizeof(buffer), 0);
      if(received <= 0 || request.body.size() > SERVER_BUFFER_SIZE)
        {
          return false;
        }
      request.body.append(buffer, received);
    }
  if(static_cast<int>(request.body.size()) > contentLength)
    {
      request.body.resize(contentLength);
    }
  return true;
}

bool jsonString(const std::string & body, const char * key,
                std::string & value)
{
  std::string pattern = "\"" + std::string(key) + "\"";
  std::size_t keyPosition = body.find(pattern);
  if(keyPosition == std::string::npos)
    {
      return false;
    }
  std::size_t colon = body.find(':', keyPosition + pattern.size());
  if(colon == std::string::npos)
    {
      return false;
    }
  std::size_t firstQuote = body.find('"', colon + 1);
  if(firstQuote == std::string::npos)
    {
      return false;
    }
  std::size_t secondQuote = firstQuote + 1;
  while(secondQuote < body.size())
    {
      if(body[secondQuote] == '"' && body[secondQuote - 1] != '\\')
        {
          break;
        }
      secondQuote++;
    }
  if(secondQuote >= body.size())
    {
      return false;
    }
  value = body.substr(firstQuote + 1, secondQuote - firstQuote - 1);
  return true;
}

bool jsonNumber(const std::string & body, const char * key, double & value)
{
  std::string pattern = "\"" + std::string(key) + "\"";
  std::size_t keyPosition = body.find(pattern);
  if(keyPosition == std::string::npos)
    {
      return false;
    }
  std::size_t colon = body.find(':', keyPosition + pattern.size());
  if(colon == std::string::npos)
    {
      return false;
    }
  const char * start = body.c_str() + colon + 1;
  while(*start != '\0' && std::isspace(static_cast<unsigned char>(*start)))
    {
      start++;
    }
  char * end = nullptr;
  errno = 0;
  value = std::strtod(start, &end);
  if(end == start || errno == ERANGE || !std::isfinite(value))
    {
      return false;
    }
  while(*end != '\0' && std::isspace(static_cast<unsigned char>(*end)))
    {
      end++;
    }
  return *end == ',' || *end == '}';
}

bool jsonInteger(const std::string & body, const char * key, int & value)
{
  double number;
  if(!jsonNumber(body, key, number))
    {
      return false;
    }
  if(std::floor(number) != number || number < INT_MIN || number > INT_MAX)
    {
      return false;
    }
  value = static_cast<int>(number);
  return true;
}

bool parseCostMode(const std::string & value, CostMode & mode)
{
  if(value == "distance")
    {
      mode = DISTANCE_COST;
      return true;
    }
  if(value == "base_time")
    {
      mode = BASE_TIME_COST;
      return true;
    }
  if(value == "simulated_time")
    {
      mode = SIMULATED_TIME_COST;
      return true;
    }
  return false;
}

const char * roadStatusText(RoadStatus status)
{
  if(status == ROAD_CONGESTED) return "congested";
  if(status == ROAD_BLOCKED) return "blocked";
  return "open";
}

bool validAlgorithm(const std::string & value)
{
  return value == "dijkstra" || value == "astar" ||
    value == "bfs" || value == "dfs";
}

int jsonResponseStatus(const std::string & body)
{
  return body.find("\"ok\":false") != std::string::npos ? 400 : 200;
}

std::string costModeText(CostMode mode)
{
  if(mode == DISTANCE_COST) return "distance";
  if(mode == SIMULATED_TIME_COST) return "simulated_time";
  return "base_time";
}

std::string routeObject(const Graph & graph, const RouteResult & result,
                        const char * algorithm, CostMode mode,
                        int startId, int destinationId)
{
  std::ostringstream output;
  output << "{\"algorithm\":\"" << algorithm << "\","
         << "\"cost_mode\":\"" << costModeText(mode) << "\","
         << "\"start_id\":" << startId << ","
         << "\"destination_id\":" << destinationId << ","
         << "\"found\":" << (result.found ? "true" : "false") << ","
         << "\"cost\":" << result.totalCost << ","
         << "\"distance_m\":" << result.totalDistanceM << ","
         << "\"time_s\":" << result.totalTimeS << ","
         << "\"vertices_expanded\":" << result.verticesExpanded << ","
         << "\"route\":[";
  for(int i = 0; i < result.pathCount; i++)
    {
      int index = graph.indexOfLocationId(result.locationIds[i]);
      if(i > 0) output << ",";
      if(index < 0)
        {
          output << "{\"id\":" << result.locationIds[i] << "}";
        }
      else
        {
          const Location & location = graph.getLocationAtIndex(index);
          output << "{\"id\":" << location.id
                 << ",\"name\":\"" << jsonEscape(location.name)
                 << "\",\"latitude\":" << location.latitude
                 << ",\"longitude\":" << location.longitude << "}";
        }
    }
  output << "]}";
  return output.str();
}

std::string routeRequest(Graph & graph, const std::string & body)
{
  int startId;
  int destinationId;
  std::string algorithm;
  std::string costMode;
  if(!jsonInteger(body, "start_id", startId) ||
     !jsonInteger(body, "destination_id", destinationId) ||
     !jsonString(body, "algorithm", algorithm) ||
     !jsonString(body, "cost_mode", costMode))
    {
      return "{\"ok\":false,\"error\":\"start_id, destination_id, algorithm, and cost_mode are required\"}";
    }
  CostMode mode;
  if(!validAlgorithm(algorithm) || !parseCostMode(costMode, mode))
    {
      return "{\"ok\":false,\"error\":\"Invalid algorithm or cost_mode\"}";
    }
  RouteResult result;
  bool found = false;
  if(algorithm == "astar")
    {
      found = RoutingAlgorithms::aStar(graph, startId, destinationId,
                                       mode, result);
    }
  else if(algorithm == "bfs")
    {
      found = RoutingAlgorithms::bfs(graph, startId, destinationId, result);
    }
  else if(algorithm == "dfs")
    {
      found = RoutingAlgorithms::dfs(graph, startId, destinationId, result);
    }
  else
    {
      algorithm = "dijkstra";
      found = RoutingAlgorithms::dijkstra(graph, startId, destinationId,
                                          mode, result);
    }
  if(!found)
    {
      return "{\"ok\":false,\"error\":\"No route found or an ID is invalid\"}";
    }
  return "{\"ok\":true,\"result\":" +
    routeObject(graph, result, algorithm.c_str(), mode, startId, destinationId) +
    "}";
}

std::string compareRequest(Graph & graph, const std::string & body)
{
  int startId;
  int destinationId;
  std::string costMode;
  if(!jsonInteger(body, "start_id", startId) ||
     !jsonInteger(body, "destination_id", destinationId) ||
     !jsonString(body, "cost_mode", costMode))
    {
      return "{\"ok\":false,\"error\":\"start_id, destination_id, and cost_mode are required\"}";
    }
  CostMode mode;
  if(!parseCostMode(costMode, mode))
    {
      return "{\"ok\":false,\"error\":\"Invalid cost_mode\"}";
    }
  RouteResult dijkstraResult;
  RouteResult aStarResult;
  bool dijkstraFound = RoutingAlgorithms::dijkstra(
    graph, startId, destinationId, mode, dijkstraResult);
  bool aStarFound = RoutingAlgorithms::aStar(
    graph, startId, destinationId, mode, aStarResult);
  if(!dijkstraFound || !aStarFound)
    {
      return "{\"ok\":false,\"error\":\"No route found or an ID is invalid\"}";
    }
  double difference = dijkstraResult.totalCost - aStarResult.totalCost;
  if(difference < 0.0) difference = -difference;
  std::ostringstream output;
  output << "{\"ok\":true,\"cost_difference\":" << difference
         << ",\"dijkstra\":"
         << routeObject(graph, dijkstraResult, "dijkstra", mode,
                        startId, destinationId)
         << ",\"astar\":"
         << routeObject(graph, aStarResult, "astar", mode,
                        startId, destinationId) << "}";
  return output.str();
}

std::string statsJson(const Graph & graph)
{
  int open = 0;
  int congested = 0;
  int blocked = 0;
  int roads = 0;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const RoadNode * current = graph.getAdjacencyAtIndex(i).getFirst();
      while(current != nullptr)
        {
          roads++;
          if(current->data.status == ROAD_CONGESTED) congested++;
          else if(current->data.status == ROAD_BLOCKED) blocked++;
          else open++;
          current = current->next;
        }
    }
  std::ostringstream output;
  output << "{\"ok\":true,\"locations\":" << graph.getLocationCount()
         << ",\"directed_roads\":" << roads
         << ",\"open_roads\":" << open
         << ",\"congested_roads\":" << congested
         << ",\"blocked_roads\":" << blocked
         << ",\"maximum_speed_kmh\":"
         << graph.getMaximumModeledSpeedKmh() << "}";
  return output.str();
}

std::string locationsJson(const Graph & graph, const std::string & query)
{
  std::ostringstream output;
  output << "{\"ok\":true,\"locations\":[";
  bool first = true;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const Location & location = graph.getLocationAtIndex(i);
      if(!query.empty() && !containsIgnoreCase(location.name, query))
        {
          continue;
        }
      if(!first) output << ",";
      first = false;
      output << "{\"id\":" << location.id
             << ",\"name\":\"" << jsonEscape(location.name)
             << "\",\"latitude\":" << location.latitude
             << ",\"longitude\":" << location.longitude << "}";
    }
  output << "]}";
  return output.str();
}

std::string networkJson(const Graph & graph)
{
  std::ostringstream output;
  output << "{\"ok\":true,\"locations\":[";
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      if(i > 0) output << ",";
      const Location & location = graph.getLocationAtIndex(i);
      output << "{\"id\":" << location.id
             << ",\"name\":\"" << jsonEscape(location.name)
             << "\",\"latitude\":" << location.latitude
             << ",\"longitude\":" << location.longitude << "}";
    }
  output << "],\"roads\":[";
  bool firstRoad = true;
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const RoadNode * current = graph.getAdjacencyAtIndex(i).getFirst();
      while(current != nullptr)
        {
          const Road & road = current->data;
          if(!firstRoad) output << ",";
          firstRoad = false;
          output << "{\"road_id\":" << road.roadId
                 << ",\"from_id\":" << road.fromId
                 << ",\"to_id\":" << road.toId
                 << ",\"one_way\":" << (road.oneWay ? "true" : "false")
                 << ",\"status\":" << road.status << "}";
          current = current->next;
        }
    }
  output << "]}";
  return output.str();
}

std::string roadJson(const Graph & graph, int roadId)
{
  for(int i = 0; i < graph.getLocationCount(); i++)
    {
      const RoadNode * current = graph.getAdjacencyAtIndex(i).getFirst();
      while(current != nullptr)
        {
          if(current->data.roadId == roadId)
            {
              const Road & road = current->data;
              std::ostringstream output;
              output << "{\"ok\":true,\"road\":{\"road_id\":"
                     << road.roadId << ",\"from_id\":" << road.fromId
                     << ",\"to_id\":" << road.toId
                     << ",\"distance_m\":" << road.distanceM
                     << ",\"base_time_s\":" << road.baseTimeS
                     << ",\"road_type\":\"" << jsonEscape(road.roadType)
                     << "\",\"road_name\":\"" << jsonEscape(road.roadName)
                     << "\",\"one_way\":" << (road.oneWay ? "true" : "false")
                      << ",\"status\":\"" << roadStatusText(road.status)
                      << "\",\"congestion_multiplier\":"
                      << road.congestionMultiplier
                     << "}}";
              return output.str();
            }
          current = current->next;
        }
    }
  return "{\"ok\":false,\"error\":\"Road ID not found\"}";
}

std::string roadStatusRequest(Graph & graph, const std::string & body)
{
  int roadId;
  std::string status;
  double multiplier = 1.0;
  if(!jsonInteger(body, "road_id", roadId) ||
     !jsonString(body, "status", status))
    {
      return "{\"ok\":false,\"error\":\"road_id and status are required\"}";
    }
  if(roadId <= 0)
    {
      return "{\"ok\":false,\"error\":\"road_id must be positive\"}";
    }
  bool updated = false;
  if(status == "open")
    {
      updated = graph.setRoadStatus(roadId, ROAD_OPEN);
    }
  else if(status == "blocked")
    {
      updated = graph.setRoadStatus(roadId, ROAD_BLOCKED);
    }
  else if(status == "congested")
    {
      if(!jsonNumber(body, "multiplier", multiplier) || multiplier < 1.0)
        {
          return "{\"ok\":false,\"error\":\"congested roads require multiplier >= 1\"}";
        }
      updated = graph.setRoadStatus(roadId, ROAD_CONGESTED, multiplier);
    }
  else
    {
      return "{\"ok\":false,\"error\":\"status must be open, congested, or blocked\"}";
    }
  if(!updated)
    {
      return "{\"ok\":false,\"error\":\"Road ID not found\"}";
    }
  return "{\"ok\":true,\"message\":\"Road status updated\"}";
}

bool readFile(const char * fileName, std::string & content)
{
  std::ifstream file(fileName, std::ios::binary);
  if(!file.is_open()) return false;
  std::ostringstream stream;
  stream << file.rdbuf();
  content = stream.str();
  return true;
}

void handleRequest(SOCKET client, Graph & graph, const HttpRequest & request)
{
  if(request.method == "OPTIONS")
    {
      sendResponse(client, 200, "text/plain", "");
      return;
    }

  std::string path = request.path;
  std::size_t queryPosition = path.find('?');
  std::string queryString;
  if(queryPosition != std::string::npos)
    {
      queryString = path.substr(queryPosition + 1);
      path = path.substr(0, queryPosition);
    }

  if(path == "/api/health")
    {
      sendResponse(client, 200, "application/json",
                   "{\"ok\":true,\"service\":\"GeoRoute\"}");
      return;
    }
  if(path == "/api/stats" && request.method == "GET")
    {
      sendResponse(client, 200, "application/json", statsJson(graph));
      return;
    }
  if(path == "/api/locations" && request.method == "GET")
    {
      std::string query;
      std::size_t queryKey = queryString.find("query=");
      if(queryKey != std::string::npos)
        {
          query = urlDecode(queryString.substr(queryKey + 6));
        }
      sendResponse(client, 200, "application/json", locationsJson(graph, query));
      return;
    }
  if(path == "/api/network" && request.method == "GET")
    {
      sendResponse(client, 200, "application/json", networkJson(graph));
      return;
    }
  if(path == "/api/route" && request.method == "POST")
    {
      std::string body = routeRequest(graph, request.body);
      sendResponse(client, jsonResponseStatus(body), "application/json", body);
      return;
    }
  if(path == "/api/compare" && request.method == "POST")
    {
      std::string body = compareRequest(graph, request.body);
      sendResponse(client, jsonResponseStatus(body), "application/json", body);
      return;
    }
  if(path == "/api/road-status" && request.method == "POST")
    {
      std::string body = roadStatusRequest(graph, request.body);
      sendResponse(client, jsonResponseStatus(body), "application/json", body);
      return;
    }
  if(path == "/api/reset-status" && request.method == "POST")
    {
      graph.resetRoadStatuses();
      sendResponse(client, 200, "application/json",
                   "{\"ok\":true,\"message\":\"Road statuses reset\"}");
      return;
    }
  if(path == "/api/road" && request.method == "GET")
    {
      std::size_t idPosition = queryString.find("id=");
      int roadId = idPosition == std::string::npos
        ? -1 : std::atoi(queryString.substr(idPosition + 3).c_str());
      std::string body = roadJson(graph, roadId);
      sendResponse(client, jsonResponseStatus(body), "application/json", body);
      return;
    }

  if(request.method == "GET")
    {
      const char * fileName = nullptr;
      const char * contentType = nullptr;
      if(path == "/" || path == "/index.html")
        {
          fileName = "web/index.html";
          contentType = "text/html; charset=utf-8";
        }
      else if(path == "/app.js")
        {
          fileName = "web/app.js";
          contentType = "application/javascript; charset=utf-8";
        }
      else if(path == "/styles.css")
        {
          fileName = "web/styles.css";
          contentType = "text/css; charset=utf-8";
        }
      if(fileName != nullptr)
        {
          std::string fileContent;
          if(readFile(fileName, fileContent))
            {
              sendResponse(client, 200, contentType, fileContent);
            }
          else
            {
              sendResponse(client, 404, "text/plain", "Static file not found");
            }
          return;
        }
    }

  sendResponse(client, request.method == "GET" ? 404 : 405,
               "application/json", "{\"ok\":false,\"error\":\"Endpoint not found\"}");
}

int main(int argc, char ** argv)
{
  const char * locationsFile = argc >= 2 ? argv[1] : "data/locations.csv";
  const char * roadsFile = argc >= 3 ? argv[2] : "data/roads.csv";
  int port = argc >= 4 ? std::atoi(argv[3]) : SERVER_PORT;

  Graph graph(1000);
  if(!CSVLoader::loadLocations(locationsFile, graph) ||
     !CSVLoader::loadRoads(roadsFile, graph))
    {
      std::cerr << "Could not load GeoRoute data." << std::endl;
      return 1;
    }

  WSADATA wsaData;
  if(WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
      std::cerr << "WSAStartup failed." << std::endl;
      return 1;
    }

  SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if(server == INVALID_SOCKET)
    {
      std::cerr << "Could not create server socket." << std::endl;
      WSACleanup();
      return 1;
    }

  sockaddr_in address;
  address.sin_family = AF_INET;
  address.sin_port = htons(static_cast<u_short>(port));
  inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
  if(bind(server, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == SOCKET_ERROR ||
     listen(server, 10) == SOCKET_ERROR)
    {
      std::cerr << "Could not bind or listen on port " << port << "." << std::endl;
      closesocket(server);
      WSACleanup();
      return 1;
    }

  std::cout << "GeoRoute server running at http://127.0.0.1:" << port
            << std::endl;
  std::cout << "Press Ctrl+C to stop." << std::endl;
  while(true)
    {
      SOCKET client = accept(server, nullptr, nullptr);
      if(client == INVALID_SOCKET)
        {
          break;
        }
      HttpRequest request;
      if(receiveRequest(client, request))
        {
          handleRequest(client, graph, request);
        }
      closesocket(client);
    }

  closesocket(server);
  WSACleanup();
  return 0;
}
