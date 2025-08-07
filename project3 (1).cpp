#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <list>
#include <limits>
#include <queue>
#include <functional>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <cctype>
#include <map>
#include <set>

using namespace std;

unordered_map<string, string> airportscity, airportsstate; // airport's city, airport's state
unordered_map<string, set<string>> statesairports;         // state's airports

class Edge
{
public:
  string destination;
  double distance;
  double cost;
  Edge(const string &dest, double dist, double c) : destination(dest), distance(dist), cost(c) {}
};

enum class WeightType : int
{
  DISTANCE = 0,
  COST,
  WEIGHTEDSUM
};

class Weights
{
public:
  double distances;
  double costs;
  Weights() : distances(0), costs(0) {}
  Weights(double &d, double &c) : distances(d), costs(c) {}
};

class Graph
{
public:
  unordered_map<string, list<Edge>> adjList;
  set<string> vertices;
  unordered_map<string, int> inbounds, outbounds;

  void addEdge(const string &origin, const string &destination, double distance, double cost)
  {
    adjList[origin].emplace_back(Edge(destination, distance, cost));
    vertices.insert(origin);
    vertices.insert(destination);
    if (inbounds.count(destination))
    {
      inbounds[destination]++;
    }
    else
    {
      inbounds.emplace(destination, 1);
    }

    if (outbounds.count(origin))
    {
      outbounds[origin]++;
    }
    else
    {
      outbounds.emplace(origin, 1);
    }
  }

  void printGraph() const
  {
    for (const auto &pair : adjList)
    {
      cout << pair.first << ": ";
      for (const auto &edge : pair.second)
      {
        cout << "(" << edge.destination << ", " << edge.distance << ", " << edge.cost << ") ";
      }
      cout << endl;
    }
  }
};

class uGraph
{
public:
  unordered_map<string, list<Edge>> adjList;
  map<tuple<string, string>, double> edges;

  void addEdge(const string &origin, const string &destination, double distance, double cost)
  {
    for (auto it = adjList[origin].begin(); it != adjList[origin].end(); ++it)
    {
      if (it->destination == destination)
      {
        return;
      }
    }
    adjList[origin].emplace_back(Edge(destination, distance, cost));
    edges[{origin, destination}] = cost; // ignore distance

    for (auto it = adjList[destination].begin(); it != adjList[destination].end(); ++it)
    {
      if (it->destination == origin)
      {
        return;
      }
    }
    adjList[destination].emplace_back(Edge(origin, distance, cost));
    edges[{destination, origin}] = cost; // ignore distance
  }

  uGraph(Graph &dg, WeightType wt = WeightType::COST)
  {
    for (auto &p : dg.adjList)
    {
      double s2d = 0, d2s = 0, weight = 0;
      for (auto &e : p.second)
      {
        weight = s2d = (wt == WeightType::COST) ? e.cost : e.distance;
        for (auto it = dg.adjList[e.destination].begin(); it != dg.adjList[e.destination].end(); ++it)
        {
          if (it->destination == p.first)
          {
            d2s = (wt == WeightType::COST) ? it->cost : it->distance;
            weight = min(s2d, d2s);
          }
        }
        addEdge(p.first, e.destination, e.distance, weight);
      }
    }
  }

  void printuGraph() const
  {
    for (auto &pair : adjList)
    {
      cout << pair.first << ": ";
      for (auto &edge : pair.second)
      {
        cout << "(" << edge.destination << ", " << edge.distance << ", " << edge.cost << ") ";
      }
      cout << endl;
    }
  }
};

Weights cal_weights(Graph &graph, vector<string> &path)
{
  Weights ws = Weights();
  int n = path.size() - 1;

  for (size_t i = 0; i < n; i++)
  {
    for (auto &p : graph.adjList[path[i]])
      if (p.destination == path[i + 1])
      {
        ws.costs += p.cost;
        ws.distances += p.distance;
      }
  }

  return ws;
}

string trim(const string &str)
{
  auto it = find_if_not(str.begin(), str.end(), [](char c)
                        { return isspace(c); });
  auto end_it = find_if_not(str.rbegin(), str.rend(), [](char c)
                            { return isspace(c); })
                    .base();
  return string(it, end_it);
}

void getCityState(const string &citystate, string &city, string &state)
{
  city = state = "";
  bool citydone = false;
  for (char c : citystate)
  {
    if (c == ',' && !citydone)
    {
      citydone = !citydone;
      continue;
    }
    if (!citydone)
      city += c;
    else
      state += c;
  }
  city = trim(city);
  state = trim(state);
}

void parseCSV(const string &filename, Graph &graph)
{
  ifstream file(filename);
  if (!file.is_open())
  {
    throw runtime_error("Cannot open file");
  }

  string line;
  getline(file, line); // skip the headline
  vector<string> tokens;
  string token;
  bool inquotes = false;
  string oc, os, dc, ds;

  while (getline(file, line))
  {
    //
    // vector<string>: origin(0), destination(1), origin_city(2), destination_city(3), distance_str(4), cost_str(5);
    token = "";
    inquotes = false;
    tokens.clear();
    for (char c : line)
    {
      if ((c == ' ' || c == '\t') && !inquotes)
      {
        continue;
      }

      if (c == '"' || c == '\'')
      {
        inquotes = !inquotes;
        continue;
      }

      if (c == ',' && !inquotes)
      {
        tokens.push_back(token);
        token = "";
        continue;
      }
      token += c;
    }
    tokens.push_back(token); // push the last token

    double distance = stod(tokens[4]);
    double cost = stod(tokens[5]);

    getCityState(tokens[2], oc, os);
    getCityState(tokens[3], dc, ds);

    airportscity.emplace(tokens[0], oc);
    airportsstate.emplace(tokens[0], os);
    airportscity.emplace(tokens[1], dc);
    airportsstate.emplace(tokens[1], ds);

    if (statesairports.find(os) != statesairports.end())
    {
      statesairports[os].insert(tokens[0]);
    }
    else // key not found
    {
      statesairports.emplace(os, set<string>());
      statesairports[os].insert(tokens[0]);
    }

    if (statesairports.find(ds) != statesairports.end())
    {
      statesairports[ds].insert(tokens[1]);
    }
    else // key not found
    {
      statesairports.emplace(ds, set<string>());
      statesairports[ds].insert(tokens[1]);
    }

    graph.addEdge(tokens[0], tokens[1], distance, cost);
  }

  file.close();
}

pair<vector<string>, double> dijkstra(const Graph &graph, const string &start, const string &end, WeightType wt = WeightType::DISTANCE)
{
  unordered_map<string, double> weights;
  unordered_map<string, string> previous;
  priority_queue<pair<double, string>, vector<pair<double, string>>, greater<pair<double, string>>> pq; // smaller higher priority

  for (const auto &pair : graph.adjList)
  {
    weights[pair.first] = numeric_limits<double>::infinity();
  }
  weights[start] = 0;
  pq.push({0, start});

  while (!pq.empty())
  {
    double current_weight = pq.top().first;
    string current = pq.top().second;
    pq.pop();

    if (current == end)
      break;

    for (const Edge &edge : graph.adjList.at(current))
    {
      double weight = current_weight + (wt == WeightType::DISTANCE ? edge.distance : edge.cost);
      if (weight < weights[edge.destination])
      {
        weights[edge.destination] = weight;
        previous[edge.destination] = current;
        pq.push({weight, edge.destination});
      }
    }
  }

  vector<string> path;
  double total_cost = weights[end];
  for (string at = end; at != start; at = previous[at])
  {
    if (previous.find(at) == previous.end())
      return {{}, -1}; // No path found
    path.push_back(at);
  }
  path.push_back(start);
  reverse(path.begin(), path.end());

  return {path, total_cost};
}

void one2all(Graph &graph, string &origin, string &state)
{
  for (auto &destination : statesairports[state])
  {
    auto result = dijkstra(graph, origin, destination);
    if (result.second != -1)
    {
      cout << "Shortest route from " << origin << " to " << destination << ": ";
      for (const string &airport : result.first)
      {
        cout << airport << " ";
      }
      Weights ws = cal_weights(graph, result.first);
      cout << ". The length is " << result.second;
      cout << ". The cost is " << ws.costs << endl;
    }
    else
    {
      cout << "No route found from " << origin << " to " << destination << "." << endl;
    }
  }
}

vector<string> shortestPathWithIntermediates(Graph &graph, const string &start, const string &end, int intermediateCount, WeightType wt = WeightType::DISTANCE)
{
  struct State
  {
    string node;
    vector<string> path;
    double weight;
    int visitedCount;
  };

  auto compare = [](const State &a, const State &b)
  {
    return a.weight > b.weight;
  };

  priority_queue<State, vector<State>, decltype(compare)> pq(compare);
  pq.push({start, {start}, 0.0, 0});

  while (!pq.empty())
  {
    State current = pq.top();
    pq.pop();

    if (current.node == end && current.visitedCount == intermediateCount)
    {
      return current.path;
    }

    if (current.visitedCount > intermediateCount)
    {
      continue;
    }

    for (const auto &edge : graph.adjList[current.node])
    {
      string nextNode = edge.destination;
      double edgeWeight = (wt == WeightType::DISTANCE ? edge.distance : edge.cost);

      if (find(current.path.begin(), current.path.end(), nextNode) == current.path.end())
      {
        vector<string> newPath = current.path;
        newPath.push_back(nextNode);
        int newVisitedCount = (nextNode != end) ? current.visitedCount + 1 : current.visitedCount;
        pq.push({nextNode, newPath, current.weight + edgeWeight, newVisitedCount});
      }
    }
  }

  return {}; // No path found
}

//---
void dfs(uGraph &ug, const string &node, unordered_set<string> &visited, vector<string> &component)
{
  visited.insert(node);
  component.push_back(node);

  for (const auto &neighbor : ug.adjList[node])
  {
    if (visited.find(neighbor.destination) == visited.end())
    {
      dfs(ug, neighbor.destination, visited, component);
    }
  }
}

vector<vector<string>> findConnectedComponents(uGraph &ug)
{
  vector<vector<string>> connectedComponents;
  unordered_set<string> visited;

  for (const auto &entry : ug.adjList)
  {
    const string &node = entry.first;
    if (visited.find(node) == visited.end())
    {
      vector<string> component;
      dfs(ug, node, visited, component);
      connectedComponents.push_back(component);
    }
  }

  return connectedComponents;
}

vector<pair<string, string>> findMST(uGraph &ug, const vector<string> &component, double &totalCost)
{
  vector<pair<string, string>> mstEdges;
  unordered_set<string> visited;
  unordered_map<string, double> key;
  unordered_map<string, string> parent;

  // Initialize key values and parent
  for (const auto &node : component)
  {
    key[node] = numeric_limits<double>::infinity();
    parent[node] = "";
  }

  // Use a priority queue to get the minimum key value
  using pq_element = pair<double, string>;
  priority_queue<pq_element, vector<pq_element>, greater<pq_element>> pq;

  // Start with the first node in the component
  string start = component[0];
  key[start] = 0;
  pq.push({0, start});
  totalCost = 0;
  while (!pq.empty())
  {
    string u = pq.top().second;
    pq.pop();

    if (visited.find(u) != visited.end())
      continue;

    visited.insert(u);

    // Add edge to MST if it's not the start node
    if (parent[u] != "")
    {
      mstEdges.push_back({parent[u], u});
      totalCost += ug.edges[{parent[u], u}];
    }

    // Update key values of adjacent vertices
    for (const auto &neighbor : ug.adjList[u])
    {
      string v = neighbor.destination;
      double weight = neighbor.cost;

      if (visited.find(v) == visited.end() && weight < key[v])
      {
        parent[v] = u;
        key[v] = weight;
        pq.push({key[v], v});
      }
    }
  }

  return mstEdges;
}

class UnionFind
{
private:
  unordered_map<string, string> parent;
  unordered_map<string, int> rank;

public:
  void makeSet(const string &item)
  {
    if (parent.find(item) == parent.end())
    {
      parent[item] = item;
      rank[item] = 0;
    }
  }

  string find(const string &item)
  {
    if (parent[item] != item)
    {
      parent[item] = find(parent[item]);
    }
    return parent[item];
  }

  void unionSets(const string &x, const string &y)
  {
    string xRoot = find(x);
    string yRoot = find(y);

    if (xRoot == yRoot)
      return;

    if (rank[xRoot] < rank[yRoot])
    {
      parent[xRoot] = yRoot;
    }
    else if (rank[xRoot] > rank[yRoot])
    {
      parent[yRoot] = xRoot;
    }
    else
    {
      parent[yRoot] = xRoot;
      rank[xRoot]++;
    }
  }
};

vector<tuple<string, string, double>> findMST(uGraph &ug, vector<string> &component)
{
  vector<tuple<string, string, double>> mstEdges;
  UnionFind uf;

  // Initialize UnionFind for the component
  for (const auto &node : component)
  {
    uf.makeSet(node);
  }

  // Sort edges by weight
  vector<tuple<string, string, double>> componentEdges;
  for (const auto &edge : ug.edges)
  {
    const auto &[e, weight] = edge;
    if (find(component.begin(), component.end(), get<0>(e)) != component.end() &&
        find(component.begin(), component.end(), get<1>(e)) != component.end())
    {
      componentEdges.emplace_back(get<0>(e), get<1>(e), weight);
    }
  }
  sort(componentEdges.begin(), componentEdges.end(),
       [](const auto &a, const auto &b)
       { return get<2>(a) < get<2>(b); });

  // Kruskal's algorithm
  for (const auto &edge : componentEdges)
  {
    const auto &[from, to, weight] = edge;
    if (uf.find(from) != uf.find(to))
    {
      uf.unionSets(from, to);
      mstEdges.push_back(edge);
    }
  }

  return mstEdges;
}

int main()
{
  // TODO 0: Create and print an empty graph
  cout << "\n===Task 0: Build an empty graph for airports==============" << endl;
  Graph graph;
  graph.printGraph();
  // TODO 1: Task 1: Build the graph of airports
  cout << "\n===Task 1: Build the graph of airports==============" << endl;
  // 1.1 parse the airport csv file, infill the empty graph, then print it
  parseCSV("airports.csv",graph);
  graph.printGraph();

  // 1.2 print all the airports, their cities and states
  // airport (city, state)
  for (const auto& [code, city] : airportscity) {
    cout << code << " (" << city << ", " << airportsstate[code] << ")" << endl;
  }

  // 1.3 print all the airports in each state
  for (const auto& [state, airports] : statesairports) {
    cout << state << ": ";
    for (const string& airport : airports)
        cout << airport << " ";
    cout << endl;
  }

  // TODO 2: Task 2: Shortest path between two airports using Dijkstra
  cout << "\n===Task 2: Shortest path between two airports using Dijkstra============" << endl;

  // 2.1 print at least 2 pairs of airports WITH shortest paths between them
 
  vector<pair<string, string>> queries = {
      {"ORD", "LAX"},  // change to match valid data
      {"JFK", "MIA"},
      {"XYZ", "LAX"},  // invalid code
      {"JFK", "ZZZ"}   // invalid code
  };

  for (const auto& [from, to] : queries) {
      cout << "Shortest route from " << from << " to " << to << ": ";

      if (graph.adjList.count(from) == 0 || graph.adjList.count(to) == 0) {
          cout << "None" << endl;
          continue;
      }

      auto result = dijkstra(graph, from, to);
      if (result.second == -1 || result.first.empty()) {
          cout << "None" << endl;
      } else {
          for (size_t i = 0; i < result.first.size(); ++i) {
              cout << result.first[i];
              if (i < result.first.size() - 1) cout << " -> ";
          }
          Weights w = cal_weights(graph, result.first);
          cout << ". The length is " << w.distances << ". The cost is " << w.costs << "." << endl;
      }
  }

  // TODO 3: Task 3: Shortest paths from one airport to all the airports in a state
  cout << "\n===Task 3: Shortest paths from one airport to all the airports in a state======" << endl;
  // 3.1 print at least 2 airports to all the airports in two NON-HOME states
  string airport1 = "ORD", airport2 = "JFK";
  string nonHome1 = "CA", nonHome2 = "TX";
  string home1 = "IL", home2 = "NY";

  one2all(graph, airport1, nonHome1);
  one2all(graph, airport1, nonHome2);
  one2all(graph, airport2, home1);
  one2all(graph, airport2, home2);

  // 3.2 print at least 2 airports to all the airports in two HOME states

  // TODO 4: Task 4: Shortest path between two airports with specified number of stops
  cout << "\n===Task 4: Shortest path between two airports with specified number of stops====" << endl;
  auto path1 = shortestPathWithIntermediates(graph, "ORD", "LAX", 2);
  auto path2 = shortestPathWithIntermediates(graph, "JFK", "SEA", 2);
  auto path3 = shortestPathWithIntermediates(graph, "ORD", "SFO", 5);
  auto path4 = shortestPathWithIntermediates(graph, "ATL", "LAX", 5);

  for (const auto& path : {path1, path2, path3, path4}) {
      if (path.empty())
          cout << "No valid path with required stops." << endl;
      else {
          for (const string& a : path) cout << a << " ";
          cout << endl;
      }
  }
  // 4.1 print at least two flights with 2 stops
  // 4.2 print at least two flights with 5 stops
  // 4.1 print at least one fail case for 4.1
  // 4.2 print at least one fail case for 4.2

  // TODO 5: Task 5: Total direct flight connections to each airport
  cout << "\n===Task 5: Total direct flight connections to each airport====" << endl;
  for (const auto& airport : graph.vertices) {
    cout << airport << " -> Inbound: " << graph.inbounds[airport]
         << ", Outbound: " << graph.outbounds[airport] << endl;
  }

  // TODO 6: Task 6: Convert the directed graph into an undirected graph
  cout << "\n===Task 6: Convert the directed graph into an undirected graph====" << endl;
  uGraph ug(graph);
  ug.printuGraph();
  // TODO 7: Task 7: Generate Minimal Spanning Trees utilizing Prim's algorithm
  cout << "\n===Task 7: Generate Minimal Spanning Trees utilizing Prim's algorithm====" << endl;
  auto components = findConnectedComponents(ug);
  for (const auto& comp : components) {
      double totalCost = 0;
      auto mst = findMST(ug, comp, totalCost);
      cout << "MST (Prim) for component: ";
      for (const auto& [u, v] : mst)
          cout << "(" << u << " - " << v << ") ";
      cout << "| Total cost: " << totalCost << endl;
  }

  // 7.1 find all connected components
  // 7.2 find the MST for each connected component

  // TODO 8: Task 8: Generate Minimal Spanning Trees utilizing Kruskal's algorithm
  cout << "\n===Task 8: Generate Minimal Spanning Trees utilizing Kruskal's algorithm====" << endl;
  for (auto& comp : components) {
    auto mstK = findMST(ug, comp);
    cout << "MST (Kruskal) for component: ";
    for (const auto& [u, v, cost] : mstK)
        cout << "(" << u << " - " << v << " = " << cost << ") ";
    cout << endl;
  }
  // 8.1 find all connected components
  // 8.2 find the MST for each connected component

  return 0;
}
