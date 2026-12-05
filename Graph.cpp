#include "Graph.h"

Graph::Graph() : index(101) {
    nodeCount = 0;
    for (int i = 0; i < MAX_NODES; i++) {
        adj[i] = NULL;
        suspicious[i] = false;
        kinds[i] = '?';
    }
}

Graph::~Graph() {
    for (int i = 0; i < nodeCount; i++) {
        EdgeNode* current = adj[i];
        while (current != NULL) {
            EdgeNode* temp = current;
            current = current->next;
            delete temp;
        }
    }
}

// finds the node number, or creates the node if it is new
int Graph::getNode(string name, char kind) {
    int number;
    if (index.get(name, number)) {
        return number;
    }
    if (nodeCount >= MAX_NODES) {
        return -1;
    }
    number = nodeCount;
    nodeCount++;
    names[number] = name;
    kinds[number] = kind;
    index.put(name, number);
    return number;
}

bool Graph::hasEdge(int a, int b) {
    EdgeNode* current = adj[a];
    while (current != NULL) {
        if (current->to == b) {
            return true;
        }
        current = current->next;
    }
    return false;
}

void Graph::addEdge(int a, int b) {
    if (a == b || hasEdge(a, b)) {
        return;
    }
    EdgeNode* x = new EdgeNode;
    x->to = b;
    x->next = adj[a];
    adj[a] = x;

    EdgeNode* y = new EdgeNode;
    y->to = a;
    y->next = adj[b];
    adj[b] = y;
}
void Graph::addConnection(Event e) {
    int ip = getNode(e.ip, 'I');
    int user = getNode(e.user, 'U');
    int server = getNode(e.server, 'S');

    if (ip < 0 || user < 0 || server < 0) {
        return;
    }
    addEdge(ip, user);
    addEdge(ip, server);
}

void Graph::markSuspicious(string name) {
    int number;
    if (index.get(name, number)) {
        suspicious[number] = true;
    }
}

int Graph::getNodeCount() {
    return nodeCount;
}

string Graph::getName(int i) {
    return names[i];
}

char Graph::getKind(int i) {
    return kinds[i];
}

bool Graph::isSuspicious(int i) {
    return suspicious[i];
}

int Graph::findNode(string name) {
    int number;
    if (index.get(name, number)) {
        return number;
    }
    return -1;
}

int Graph::getNeighbors(int i, int out[]) {
    int count = 0;
    EdgeNode* current = adj[i];
    while (current != NULL) {
        out[count] = current->to;
        count++;
        current = current->next;
    }
    return count;
}

// Breadth first search using a simple array as the queue.
// order[] gets the nodes in the order found, dist[node] is the hops from start.
int Graph::bfs(int start, int order[], int dist[]) {
    bool visited[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++) {
        visited[i] = false;
    }

    int head = 0;
    int tail = 0;

    order[tail] = start;
    tail++;
    visited[start] = true;
    dist[start] = 0;

    while (head < tail) {
        int current = order[head];
        head++;

        EdgeNode* e = adj[current];
        while (e != NULL) {
            if (!visited[e->to]) {
                visited[e->to] = true;
                dist[e->to] = dist[current] + 1;
                order[tail] = e->to;
                tail++;
            }
            e = e->next;
        }
    }
    return tail;
}

// Depth first search using recursion
void Graph::dfsVisit(int node, bool visited[], int order[], int& n) {
    visited[node] = true;
    order[n] = node;
    n++;

    EdgeNode* e = adj[node];
    while (e != NULL) {
        if (!visited[e->to]) {
            dfsVisit(e->to, visited, order, n);
        }
        e = e->next;
    }
}

int Graph::dfs(int start, int order[]) {
    bool visited[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++) {
        visited[i] = false;
    }
    int n = 0;
    dfsVisit(start, visited, order, n);
    return n;
}
