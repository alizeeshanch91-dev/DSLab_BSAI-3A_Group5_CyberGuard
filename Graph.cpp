#include <iostream>
#include "Graph.h"

Graph::Graph() : index(101) 
{
    nodeCount = 0;
    for (int i = 0; i < MAX_NODES; i++) 
    {
        adj[i] = NULL;
        suspicious[i] = false;
        kinds[i] = '?';
    }
}

Graph::~Graph() 
{
    for (int i = 0; i < nodeCount; i++) 
    {
        EdgeNode* current = adj[i];
        while (current != NULL) 
        {
            EdgeNode* temp = current;
            current = current->next;
            delete temp;
        }
    }
}

// finds the node number, or creates the node if it is new
int Graph::getNode(string name, char kind) 
{
    int number;
    if (index.get(name, number)) 
        return number;
    
    if (nodeCount >= MAX_NODES) 
        return -1;
    
    number = nodeCount;
    nodeCount++;
    names[number] = name;
    kinds[number] = kind;
    index.put(name, number);
    return number;
}

bool Graph::hasEdge(int a, int b) 
{
    EdgeNode* current = adj[a];
    while (current != NULL) {
        if (current->to == b) 
            return true;
        current = current->next;
    }
    return false;
}

void Graph::addEdge(int a, int b) 
{
    if (a == b || hasEdge(a, b)) 
        return;

    EdgeNode* x = new EdgeNode;
    x->to = b;
    x->next = adj[a];
    adj[a] = x;

    EdgeNode* y = new EdgeNode;
    y->to = a;
    y->next = adj[b];
    adj[b] = y;
}

string Graph::kindName(char kind) 
{
    if (kind == 'I') 
        return "IP";
    else if (kind == 'U') 
        return "User";
    else 
        return "Server";
}

void Graph::addConnection(Event e) 
{
    int ip = getNode(e.ip, 'I');
    int user = getNode(e.user, 'U');
    int server = getNode(e.server, 'S');

    if (ip < 0 || user < 0 || server < 0) 
        return;
    
    addEdge(ip, user);
    addEdge(ip, server);
}

void Graph::markSuspicious(string name) 
{
    int number;
    if (index.get(name, number)) 
        suspicious[number] = true;
}

void Graph::printGraph() 
{
    if (nodeCount == 0) 
    {
        cout << "Graph is empty. Process some events first." << endl;
        return;
    }
    for (int i = 0; i < nodeCount; i++) 
    {
        cout << "[" << kindName(kinds[i]) << "] " << names[i];
        if (suspicious[i]) 
            cout << " (SUSPICIOUS)";
        
        cout << " -> ";
        EdgeNode* current = adj[i];
        while (current != NULL) 
        {
            cout << names[current->to] << "  ";
            current = current->next;
        }
        cout << endl;
    }
}

// Breadth first search using a simple array as the queue.
// Fills order[] with the nodes found and dist[] with the hops from start.
int Graph::bfs(int start, int order[], int dist[]) 
{
    bool visited[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++) 
        visited[i] = false;

    int queue[MAX_NODES];
    int head = 0;
    int tail = 0;

    queue[tail] = start;
    tail++;
    visited[start] = true;
    dist[start] = 0;

    while (head < tail) 
    {
        int current = queue[head];
        head++;

        EdgeNode* e = adj[current];
        while (e != NULL) 
        {
            if (!visited[e->to]) 
            {
                visited[e->to] = true;
                dist[e->to] = dist[current] + 1;
                queue[tail] = e->to;
                tail++;
            }
            e = e->next;
        }
    }

    for (int i = 0; i < tail; i++) 
        order[i] = queue[i];
 
    return tail;
}

void Graph::showBFS(string name) 
{
    int start;
    if (!index.get(name, start)) 
    {
        cout << "Node not found: " << name << endl;
        return;
    }

    int order[MAX_NODES];
    int dist[MAX_NODES];
    int n = bfs(start, order, dist);

    cout << "BFS (closest first) from " << name << ":" << endl;
    for (int i = 0; i < n; i++) 
    {
        int node = order[i];
        cout << "  " << dist[node] << " hop(s): " << names[node]
             << " [" << kindName(kinds[node]) << "]";
        if (suspicious[node]) 
            cout << " (SUSPICIOUS)";
        
        cout << endl;
    }
}

// Depth first search using recursion
void Graph::dfsVisit(int node, bool visited[]) 
{
    visited[node] = true;
    cout << names[node] << "  ";

    EdgeNode* e = adj[node];
    while (e != NULL) 
    {
        if (!visited[e->to]) 
            dfsVisit(e->to, visited);
       
        e = e->next;
    }
}

void Graph::showDFS(string name) 
{
    int start;
    if (!index.get(name, start)) 
    {
        cout << "Node not found: " << name << endl;
        return;
    }

    bool visited[MAX_NODES];
    for (int i = 0; i < MAX_NODES; i++) 
        visited[i] = false;

    cout << "DFS from " << name << ":" << endl << "  ";
    dfsVisit(start, visited);
    cout << endl;
}

void Graph::reportSuspicious() 
{
    bool found = false;

    for (int i = 0; i < nodeCount; i++) 
    {
        if (!suspicious[i]) 
            continue;
        
        found = true;

        cout << "Suspicious " << kindName(kinds[i]) << ": " << names[i] << endl;

        cout << "  Touched: ";
        EdgeNode* e = adj[i];
        while (e != NULL) 
        {
            cout << names[e->to] << "  ";
            e = e->next;
        }
        cout << endl;

        // other suspicious nodes within 2 hops share a server or a user
        int order[MAX_NODES];
        int dist[MAX_NODES];
        int n = bfs(i, order, dist);

        bool shared = false;
        for (int k = 0; k < n; k++) 
        {
            int node = order[k];
            if (node != i && suspicious[node] && dist[node] <= 2) 
            {
                if (!shared) 
                {
                    cout << "  Shares a server/user with: ";
                    shared = true;
                }
                cout << names[node] << "  ";
            }
        }
        if (shared)
            cout << endl;
        else
            cout << "  Shares nothing with other suspicious nodes." << end;
    }
    if (!found) 
        cout << "No suspicious nodes yet." << endl;
}
