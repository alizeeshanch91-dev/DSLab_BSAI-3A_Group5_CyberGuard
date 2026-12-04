#include <fstream>
#include <sstream>
#include "Api.h"
#include "Event.h"
#include "Queue.h"
#include "Stack.h"
#include "Heap.h"
#include "RuleEngine.h"
#include "Graph.h"

// PART 6 - The whole CyberGuard state lives here, the browser asks for it

static Queue eventQueue;
static RuleEngine rules;
static Heap pending;
static Stack history;
static Graph graph;

static bool fileLoaded = false;
static int nextAlertId = 1;
static int processed = 0;
static int raised = 0;
static int criticalCount = 0;
static int highCount = 0;
static int mediumCount = 0;
static int lowCount = 0;

// ---------- small helpers to write JSON by hand ----------

static string quote(string s) {
    string out = "\"";
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '"' || s[i] == '\\') {
            out += '\\';
        }
        if ((unsigned char)s[i] >= 32) {
            out += s[i];
        }
    }
    out += "\"";
    return out;
}

static string errorJson(string message) {
    return "{\"ok\":false,\"error\":" + quote(message) + "}";
}

static string alertJson(Alert a) {
    string j = "{";
    j += "\"id\":" + to_string(a.alertId);
    j += ",\"severity\":" + to_string(a.severity);
    j += ",\"label\":" + quote(severityLabel(a.severity));
    j += ",\"eventId\":" + to_string(a.event.id);
    j += ",\"hour\":" + to_string(a.event.hour);
    j += ",\"ip\":" + quote(a.event.ip);
    j += ",\"user\":" + quote(a.event.user);
    j += ",\"server\":" + quote(a.event.server);
    j += ",\"type\":" + quote(a.event.type);
    j += ",\"reason\":" + quote(a.reason);
    j += "}";
    return j;
}

static string nameList(int nodes[], int count) {
    string j = "[";
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            j += ",";
        }
        j += quote(graph.getName(nodes[i]));
    }
    j += "]";
    return j;
}

// reads ?key=value from the query, only letters, digits and . - _ are allowed
static string getParam(string query, string key) {
    string start = key + "=";
    size_t pos = query.find(start);
    if (pos == string::npos) {
        return "";
    }
    pos = pos + start.length();

    string value = "";
    while (pos < query.length() && query[pos] != '&') {
        char c = query[pos];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
        if (!ok) {
            return "";
        }
        value += c;
        pos++;
    }
    return value;
}

static string readFile(string name, int& status) {
    ifstream file(name.c_str(), ios::binary);
    if (!file) {
        status = 404;
        return "File not found: " + name;
    }
    ostringstream text;
    text << file.rdbuf();
    return text.str();
}

// ---------- the actions ----------

static string apiLoad() {
    if (fileLoaded) {
        return errorJson("events.txt was already loaded. Restart the program to load it again.");
    }
    ifstream file("events.txt");
    if (!file) {
        return errorJson("Could not open events.txt (keep it in the same folder as the program).");
    }

    Event e;
    int count = 0;
    while (file >> e.id >> e.hour >> e.ip >> e.user >> e.server >> e.type >> e.sizeMB) {
        eventQueue.enqueue(e);
        count++;
    }
    fileLoaded = true;
    return "{\"ok\":true,\"loaded\":" + to_string(count) + "}";
}

static string apiProcess() {
    if (eventQueue.isEmpty()) {
        return errorJson("Queue is empty. Load events first.");
    }

    string list = "";
    int done = 0;
    int flagged = 0;
    Event e;

    while (eventQueue.dequeue(e)) {
        processed++;
        done++;
        graph.addConnection(e);

        int severity;
        string reason;
        if (rules.checkEvent(e, severity, reason)) {
            Alert a;
            a.alertId = nextAlertId;
            nextAlertId++;
            a.event = e;
            a.severity = severity;
            a.reason = reason;

            pending.push(a);
            graph.markSuspicious(e.ip);
            raised++;

            if (severity >= 9) {
                criticalCount++;
            }
            else if (severity >= 7) {
                highCount++;
            }
            else if (severity >= 5) {
                mediumCount++;
            }
            else {
                lowCount++;
            }

            if (flagged > 0) {
                list += ",";
            }
            list += alertJson(a);
            flagged++;
        }
    }
    return "{\"ok\":true,\"processed\":" + to_string(done) + ",\"alerts\":[" + list + "]}";
}

static string apiReview() {
    Alert a;
    if (!pending.pop(a)) {
        return errorJson("No pending alerts.");
    }
    history.push(a);
    return "{\"ok\":true,\"alert\":" + alertJson(a) + "}";
}

static string apiUndo() {
    Alert a;
    if (!history.pop(a)) {
        return errorJson("Nothing to undo.");
    }
    pending.push(a);
    return "{\"ok\":true,\"alert\":" + alertJson(a) + "}";
}

static string apiBlacklist(string ip) {
    if (ip == "") {
        return errorJson("Give an IP like 8.8.8.8");
    }
    rules.addToBlacklist(ip);
    return "{\"ok\":true,\"ip\":" + quote(ip) + "}";
}

static string apiState() {
    string j = "{\"ok\":true";
    j += ",\"queue\":" + to_string(eventQueue.size());
    j += ",\"processed\":" + to_string(processed);
    j += ",\"raised\":" + to_string(raised);
    j += ",\"critical\":" + to_string(criticalCount);
    j += ",\"high\":" + to_string(highCount);
    j += ",\"medium\":" + to_string(mediumCount);
    j += ",\"low\":" + to_string(lowCount);
    j += ",\"pendingCount\":" + to_string(pending.size());
    j += ",\"reviewed\":" + to_string(history.size());

    // pending alerts in review order: copy them into a second heap and pop
    int n = pending.size();
    Alert* items = new Alert[n + 1];
    pending.getAll(items);
    Heap sorter;
    for (int i = 0; i < n; i++) {
        sorter.push(items[i]);
    }
    delete[] items;

    j += ",\"pending\":[";
    Alert a;
    int k = 0;
    while (sorter.pop(a)) {
        if (k > 0) {
            j += ",";
        }
        j += alertJson(a);
        k++;
    }
    j += "]";

    j += ",\"history\":[";
    for (int i = 0; i < history.size() && i < 20; i++) {
        history.getAt(i, a);
        if (i > 0) {
            j += ",";
        }
        j += alertJson(a);
    }
    j += "]}";
    return j;
}

static string apiGraph() {
    int count = graph.getNodeCount();

    string j = "{\"ok\":true,\"nodes\":[";
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            j += ",";
        }
        j += "{\"name\":" + quote(graph.getName(i));
        j += ",\"kind\":" + quote(string(1, graph.getKind(i)));
        j += ",\"suspicious\":";
        j += graph.isSuspicious(i) ? "true" : "false";
        j += "}";
    }

    j += "],\"edges\":[";
    int neighbors[MAX_NODES];
    bool first = true;
    for (int i = 0; i < count; i++) {
        int c = graph.getNeighbors(i, neighbors);
        for (int k = 0; k < c; k++) {
            if (neighbors[k] > i) {
                if (!first) {
                    j += ",";
                }
                j += "[" + to_string(i) + "," + to_string(neighbors[k]) + "]";
                first = false;
            }
        }
    }
    j += "]}";
    return j;
}

static string apiTrace(string name) {
    int start = graph.findNode(name);
    if (start < 0) {
        return errorJson("Node not found: " + name);
    }

    int order[MAX_NODES];
    int dist[MAX_NODES];
    int n = graph.bfs(start, order, dist);

    string j = "{\"ok\":true,\"start\":" + quote(name) + ",\"bfs\":[";
    for (int i = 0; i < n; i++) {
        int node = order[i];
        if (i > 0) {
            j += ",";
        }
        j += "{\"name\":" + quote(graph.getName(node));
        j += ",\"kind\":" + quote(string(1, graph.getKind(node)));
        j += ",\"dist\":" + to_string(dist[node]);
        j += ",\"suspicious\":";
        j += graph.isSuspicious(node) ? "true" : "false";
        j += "}";
    }

    int deep[MAX_NODES];
    int m = graph.dfs(start, deep);
    j += "],\"dfs\":" + nameList(deep, m) + "}";
    return j;
}

static string apiReport() {
    string j = "{\"ok\":true,\"items\":[";
    int count = graph.getNodeCount();
    bool first = true;

    for (int i = 0; i < count; i++) {
        if (!graph.isSuspicious(i)) {
            continue;
        }

        int touched[MAX_NODES];
        int t = graph.getNeighbors(i, touched);

        // suspicious nodes within 2 hops share a server or a user with this one
        int order[MAX_NODES];
        int dist[MAX_NODES];
        int n = graph.bfs(i, order, dist);
        int shares[MAX_NODES];
        int s = 0;
        for (int k = 0; k < n; k++) {
            int node = order[k];
            if (node != i && graph.isSuspicious(node) && dist[node] <= 2) {
                shares[s] = node;
                s++;
            }
        }

        if (!first) {
            j += ",";
        }
        j += "{\"name\":" + quote(graph.getName(i));
        j += ",\"touched\":" + nameList(touched, t);
        j += ",\"shares\":" + nameList(shares, s) + "}";
        first = false;
    }
    j += "]}";
    return j;
}

// ---------- decides what to do with a request ----------

string handleRequest(string method, string path, string query, bool hasToken,
                     int& status, string& contentType) {
    status = 200;
    contentType = "application/json";

    if (method != "GET" && method != "POST") {
        status = 405;
        return errorJson("Method not allowed");
    }

    // the web page itself
    if (path == "/" || path == "/index.html") {
        contentType = "text/html; charset=utf-8";
        return readFile("index.html", status);
    }
    if (path == "/style.css") {
        contentType = "text/css; charset=utf-8";
        return readFile("style.css", status);
    }
    if (path == "/app.js") {
        contentType = "application/javascript; charset=utf-8";
        return readFile("app.js", status);
    }

    if (path.substr(0, 5) != "/api/") {
        status = 404;
        return errorJson("Not found");
    }

    // buttons that change things must be POST and carry our own header,
    // so another website cannot press them for you
    bool changes = (path == "/api/load" || path == "/api/process" || path == "/api/review" ||
                    path == "/api/undo" || path == "/api/blacklist");
    if (changes && (method != "POST" || !hasToken)) {
        status = 403;
        return errorJson("Forbidden");
    }

    if (path == "/api/state") {
        return apiState();
    }
    else if (path == "/api/load") {
        return apiLoad();
    }
    else if (path == "/api/process") {
        return apiProcess();
    }
    else if (path == "/api/review") {
        return apiReview();
    }
    else if (path == "/api/undo") {
        return apiUndo();
    }
    else if (path == "/api/blacklist") {
        return apiBlacklist(getParam(query, "ip"));
    }
    else if (path == "/api/graph") {
        return apiGraph();
    }
    else if (path == "/api/trace") {
        return apiTrace(getParam(query, "name"));
    }
    else if (path == "/api/report") {
        return apiReport();
    }

    status = 404;
    return errorJson("Unknown command");
}
