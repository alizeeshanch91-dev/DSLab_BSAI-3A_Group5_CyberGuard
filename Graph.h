#pragma once
#include "Event.h"
#include "HashTable.h"

// PART 5 - Graph (adjacency list).
// Nodes are IPs, users and servers. Edges: IP - user and IP - server.

const int MAX_NODES = 200;

struct EdgeNode {
    int to;
    EdgeNode* next;
};

class Graph {
private:
    string names[MAX_NODES];
    char kinds[MAX_NODES];          // 'I' = IP, 'U' = user, 'S' = server
    bool suspicious[MAX_NODES];
    EdgeNode* adj[MAX_NODES];
    int nodeCount;
    HashTable index;                // name -> node number

    int getNode(string name, char kind);
    bool hasEdge(int a, int b);
    void addEdge(int a, int b);
    void dfsVisit(int node, bool visited[], int order[], int& n);

public:
    Graph();
    ~Graph();

    void addConnection(Event e);
    void markSuspicious(string name);

    int getNodeCount();
    string getName(int i);
    char getKind(int i);
    bool isSuspicious(int i);
    int findNode(string name);                  // -1 if not found
    int getNeighbors(int i, int out[]);         // fills out[], returns how many

    int bfs(int start, int order[], int dist[]);   // closest first
    int dfs(int start, int order[]);               // goes deep first
};
