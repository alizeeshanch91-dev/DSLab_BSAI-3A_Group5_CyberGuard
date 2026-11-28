#pragma once
#include "Event.h"
#include "HashTable.h"

// Graph (adjacency list).
// Nodes are IPs, users and servers. Edges: IP - user and IP - server.

const int MAX_NODES = 200;

struct EdgeNode 
{
    int to;
    EdgeNode* next;
};

class Graph 
{
private:
    string names[MAX_NODES];
    char kinds[MAX_NODES];          // 'I' = IP 'U' = user 'S' = server
    bool suspicious[MAX_NODES];
    EdgeNode* adj[MAX_NODES];
    int nodeCount;
    HashTable index;                // name -> node number

    int getNode(string name, char kind);
    bool hasEdge(int a, int b);
    void addEdge(int a, int b);
    string kindName(char kind);
    int bfs(int start, int order[], int dist[]);
    void dfsVisit(int node, bool visited[]);

public:
    Graph();
    ~Graph();

    void addConnection(Event e);
    void markSuspicious(string name);

    void printGraph();
    void showBFS(string name);
    void showDFS(string name);
    void reportSuspicious();
};
