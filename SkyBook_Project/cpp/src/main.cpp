#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "Ws2_32.lib")
using namespace std;

struct Flight {
    string id, from, to, depart, arrive, date;
    double price;
    int seats, capacity;
};
struct Booking {
    string pnr, flightId, name, email, seat, date;
    bool active = true;
    bool waitlisted = false;
};
struct WaitEntry { string name, email, seat, date; };

vector<Flight> flights = {
    {"SK101","Pune","Delhi","08:00","10:10","2026-10-20",4200,4,4},
    {"SK205","Mumbai","Dubai","09:30","12:00","2026-10-20",12500,3,3},
    {"SK318","Delhi","New York","22:00","07:30","2026-10-20",38900,2,2},
    {"SK422","Mumbai","Paris","14:15","19:10","2026-10-21",31200,3,3},
    {"SK509","Pune","Bengaluru","11:20","13:00","2026-10-21",3600,5,5},
    {"SK611","Delhi","Tokyo","23:10","10:45","2026-10-22",42700,2,2},
    {"SK720","Mumbai","Pune","18:20","19:25","2026-10-22",2400,4,4},
    {"SK834","Bengaluru","Dubai","06:40","09:20","2026-10-23",11800,3,3}
};
unordered_map<string, Booking> bookings;
unordered_map<string, queue<WaitEntry>> waiting;
const string DATA_DIR = "cpp/data";
const string BOOKINGS_FILE = "cpp/data/bookings.txt";

string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if ((unsigned char)c >= 32) out += c;
    }
    return out;
}
string field(const string& body, const string& key) {
    string needle = "\"" + key + "\"";
    size_t p = body.find(needle);
    if (p == string::npos) return "";
    p = body.find(':', p + needle.size());
    if (p == string::npos) return "";
    p++;
    while (p < body.size() && isspace((unsigned char)body[p])) p++;
    if (p >= body.size()) return "";
    if (body[p] == '"') {
        p++; string out; bool esc = false;
        for (; p < body.size(); p++) {
            char c = body[p];
            if (esc) { if (c == 'n') out += '\n'; else out += c; esc = false; }
            else if (c == '\\') esc = true;
            else if (c == '"') break;
            else out += c;
        }
        return out;
    }
    size_t e = p;
    while (e < body.size() && body[e] != ',' && body[e] != '}' && !isspace((unsigned char)body[e])) e++;
    return body.substr(p, e-p);
}
string makePnr() {
    static mt19937 rng((unsigned)time(nullptr));
    const char* chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    string p = "SB";
    for (int i=0;i<6;i++) p += chars[rng()%32];
    while (bookings.count(p)) { p = "SB"; for(int i=0;i<6;i++) p += chars[rng()%32]; }
    return p;
}
Flight* getFlight(const string& id) {
    for (auto& f : flights) if (f.id == id) return &f;
    return nullptr;
}
string bookingJson(const Booking& b) {
    return "{\"pnr\":\""+jsonEscape(b.pnr)+"\",\"flightId\":\""+jsonEscape(b.flightId)+
    "\",\"name\":\""+jsonEscape(b.name)+"\",\"email\":\""+jsonEscape(b.email)+
    "\",\"seat\":\""+jsonEscape(b.seat)+"\",\"date\":\""+jsonEscape(b.date)+
    "\",\"active\":"+(b.active?"true":"false")+",\"waitlisted\":"+(b.waitlisted?"true":"false")+"}";
}
string flightsJson() {
    string out = "[";
    for (size_t i=0;i<flights.size();i++) {
        const auto& f=flights[i]; if(i) out+=",";
        out += "{\"id\":\""+f.id+"\",\"from\":\""+f.from+"\",\"to\":\""+f.to+
        "\",\"depart\":\""+f.depart+"\",\"arrive\":\""+f.arrive+"\",\"date\":\""+f.date+
        "\",\"price\":"+to_string((int)f.price)+",\"seats\":"+to_string(f.seats)+
        ",\"capacity\":"+to_string(f.capacity)+"}";
    }
    return out+"]";
}
void saveData() {
    ofstream out(BOOKINGS_FILE, ios::trunc);
    for (const auto& kv : bookings) {
        const Booking& b=kv.second;
        out << b.pnr << '\t' << b.flightId << '\t' << b.name << '\t' << b.email << '\t'
            << b.seat << '\t' << b.date << '\t' << b.active << '\t' << b.waitlisted << '\n';
    }
}
void loadData() {
    CreateDirectoryA("cpp", NULL); CreateDirectoryA("cpp/data", NULL);
    ifstream in(BOOKINGS_FILE);
    string line;
    while(getline(in,line)) {
        stringstream ss(line); vector<string> x; string part;
        while(getline(ss,part,'\t')) x.push_back(part);
        if(x.size()<8) continue;
        Booking b; b.pnr=x[0]; b.flightId=x[1]; b.name=x[2]; b.email=x[3]; b.seat=x[4];
        b.date=x[5]; b.active=(x[6]=="1"); b.waitlisted=(x[7]=="1");
        bookings[b.pnr]=b;
    }
    for(auto& f:flights) f.seats=f.capacity;
    for(const auto& kv:bookings) {
        const Booking& b=kv.second;
        if(b.active && !b.waitlisted) if(auto f=getFlight(b.flightId)) f->seats=max(0,f->seats-1);
        // Waiting list is reconstructed from active waitlisted bookings in FIFO order below.
    }
    vector<Booking> wl;
    for(const auto& kv:bookings) if(kv.second.active && kv.second.waitlisted) wl.push_back(kv.second);
    sort(wl.begin(),wl.end(),[](const Booking&a,const Booking&b){return a.pnr<b.pnr;});
    for(const auto& b:wl) waiting[b.flightId].push({b.name,b.email,b.seat,b.date});
}
string readFile(const string& path) {
    ifstream in(path, ios::binary);
    if(!in) return "";
    stringstream ss; ss << in.rdbuf(); return ss.str();
}
string mimeType(const string& path) {
    if(path.size()>=5 && path.substr(path.size()-5)==".html") return "text/html; charset=utf-8";
    if(path.size()>=4 && path.substr(path.size()-4)==".css") return "text/css; charset=utf-8";
    if(path.size()>=3 && path.substr(path.size()-3)==".js") return "application/javascript; charset=utf-8";
    if(path.size()>=4 && path.substr(path.size()-4)==".svg") return "image/svg+xml";
    return "text/plain; charset=utf-8";
}
string response(int status, const string& contentType, const string& body) {
    string statusText = status==200?"OK":status==201?"Created":status==400?"Bad Request":status==404?"Not Found":status==409?"Conflict": "Internal Server Error";
    return "HTTP/1.1 "+to_string(status)+" "+statusText+"\r\nContent-Type: "+contentType+
    "\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nConnection: close\r\nContent-Length: "+
    to_string(body.size())+"\r\n\r\n"+body;
}
string apiResponse(int status, const string& msg, const string& extra="") {
    return response(status,"application/json; charset=utf-8","{\"message\":\""+jsonEscape(msg)+"\""+(extra.empty()?"":","+extra)+"}");
}
string handleApi(const string& method, const string& target, const string& body, int& status, string& type) {
    type="application/json; charset=utf-8";
    if(target=="/api/flights" && method=="GET") { status=200; return flightsJson(); }
    if(target=="/api/bookings" && method=="GET") {
        string out="[";
        bool first=true;
        for(const auto& kv:bookings) if(kv.second.active) { if(!first) out+=","; first=false; out+=bookingJson(kv.second); }
        out+="]"; status=200; return out;
    }
    if(target.rfind("/api/lookup",0)==0 && method=="GET") {
        string pnr;
        size_t p=target.find("pnr=");
        if(p!=string::npos) pnr=target.substr(p+4);
        for(char& c:pnr) if(c=='%') c=' ';
        transform(pnr.begin(),pnr.end(),pnr.begin(),[](unsigned char c){return (char)toupper(c);});
        auto it=bookings.find(pnr);
        if(it==bookings.end() || !it->second.active) { status=404; return "{\"message\":\"No active booking found for that PNR.\"}"; }
        status=200; return "{\"message\":\"Booking found.\",\"booking\":"+bookingJson(it->second)+"}";
    }
    if(target=="/api/book" && method=="POST") {
        string id=field(body,"flightId"), name=field(body,"name"), email=field(body,"email"), seat=field(body,"seat"), date=field(body,"date");
        Flight* f=getFlight(id);
        if(!f || name.empty() || email.empty() || seat.empty() || date.empty()) { status=400; return "{\"message\":\"Please complete all fields and choose a valid flight.\"}"; }
        if(email.find('@')==string::npos) { status=400; return "{\"message\":\"Enter a valid email address.\"}"; }
        for(const auto& kv:bookings) {
            const Booking& b=kv.second;
            if(b.active && !b.waitlisted && b.flightId==id && b.date==date && b.seat==seat) {
                status=409; return "{\"message\":\"That seat is already booked for this flight and date. Choose another seat.\"}";
            }
        }
        Booking b; b.pnr=makePnr(); b.flightId=id; b.name=name; b.email=email; b.seat=seat; b.date=date;
        if(f->seats>0) { f->seats--; b.waitlisted=false; }
        else { b.waitlisted=true; waiting[id].push({name,email,seat,date}); }
        bookings[b.pnr]=b; saveData(); status=201;
        return "{\"message\":\""+string(b.waitlisted?"Flight is full. You have been added to the waiting list.":"Booking confirmed!")+"\",\"booking\":"+bookingJson(b)+",\"flights\":"+flightsJson()+"}";
    }
    if(target=="/api/cancel" && method=="POST") {
        string pnr=field(body,"pnr");
        transform(pnr.begin(),pnr.end(),pnr.begin(),[](unsigned char c){return (char)toupper(c);});
        auto it=bookings.find(pnr);
        if(it==bookings.end() || !it->second.active) { status=404; return "{\"message\":\"Active booking not found.\"}"; }
        Booking& b=it->second; b.active=false;
        Flight* f=getFlight(b.flightId);
        if(!b.waitlisted && f) {
            if(!waiting[b.flightId].empty()) {
                WaitEntry w=waiting[b.flightId].front(); waiting[b.flightId].pop();
                // Promote the earliest matching active waitlisted booking and keep its original PNR.
                for (auto& entry : bookings) {
                    Booking& candidate = entry.second;
                    if (candidate.active && candidate.waitlisted && candidate.flightId==b.flightId &&
                        candidate.name==w.name && candidate.email==w.email && candidate.seat==w.seat && candidate.date==w.date) {
                        candidate.waitlisted=false;
                        break;
                    }
                }
                // Keep the seat count unchanged: the freed seat goes directly to the waiting passenger.
            } else if(f) f->seats=min(f->capacity,f->seats+1);
        } else {
            // Rebuild queue from remaining active waitlist entries to avoid stale cancelled entries.
            waiting[b.flightId]=queue<WaitEntry>();
            vector<Booking> wl;
            for(const auto& kv:bookings) if(kv.second.active && kv.second.waitlisted && kv.second.flightId==b.flightId) wl.push_back(kv.second);
            sort(wl.begin(),wl.end(),[](const Booking&a,const Booking&b){return a.pnr<b.pnr;});
            for(const auto& q:wl) waiting[b.flightId].push({q.name,q.email,q.seat,q.date});
        }
        saveData(); status=200;
        return "{\"message\":\"Booking cancelled successfully.\",\"flights\":"+flightsJson()+"}";
    }
    if(target=="/api/waitlist" && method=="GET") {
        string out="[";
        bool first=true;
        for(const auto& kv:bookings) if(kv.second.active && kv.second.waitlisted) { if(!first)out+=",";first=false;out+=bookingJson(kv.second);}
        out+="]"; status=200; return out;
    }
    status=404; return "{\"message\":\"API endpoint not found.\"}";
}
void serveClient(SOCKET client) {
    string req; char buf[4096]; int n;
    while((n=recv(client,buf,sizeof(buf),0))>0) {
        req.append(buf,n);
        size_t headerEnd=req.find("\r\n\r\n");
        if(headerEnd!=string::npos) {
            size_t clpos=req.find("Content-Length:");
            size_t contentLength=0;
            if(clpos!=string::npos && clpos<headerEnd) {
                clpos+=15; while(clpos<req.size() && isspace((unsigned char)req[clpos]))clpos++;
                contentLength=atoi(req.c_str()+clpos);
            }
            if(req.size()>=headerEnd+4+contentLength) break;
        }
        if(req.size()>2*1024*1024) break;
    }
    size_t h=req.find("\r\n\r\n");
    if(h==string::npos) { string r=response(400,"text/plain","Bad request"); send(client,r.c_str(),(int)r.size(),0); closesocket(client); return; }
    string headers=req.substr(0,h), body=req.substr(h+4);
    stringstream hs(headers); string method,target,version; hs>>method>>target>>version;
    int status=200; string type, out;
    if(method=="OPTIONS") out=response(200,"text/plain","");
    else if(target.rfind("/api/",0)==0) {
        out=response(200,"application/json; charset=utf-8","");
        string result=handleApi(method,target,body,status,type);
        out=response(status,type,result);
    } else {
        size_t q=target.find('?'); if(q!=string::npos) target=target.substr(0,q);
        if(target=="/") target="/index.html";
        if(target.find("..")!=string::npos || target.find('\\')!=string::npos) out=response(400,"text/plain","Invalid path");
        else {
            string path="frontend"+target;
            string content=readFile(path);
            if(content.empty()) out=response(404,"text/plain","File not found. Open the site through run.bat.");
            else out=response(200,mimeType(path),content);
        }
    }
    size_t sent=0;
    while(sent<out.size()) { int s=send(client,out.c_str()+sent,(int)(out.size()-sent),0); if(s<=0)break; sent+=s; }
    closesocket(client);
}
int main() {
    loadData();
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0) { cerr<<"Could not initialize Windows networking.\n"; return 1; }
    SOCKET server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(server==INVALID_SOCKET) { cerr<<"Could not create server socket.\n"; WSACleanup(); return 1; }
    sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_addr.s_addr=htonl(INADDR_ANY); addr.sin_port=htons(8080);
    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR || listen(server,SOMAXCONN)==SOCKET_ERROR) {
        cerr<<"Could not start server on port 8080. Close another app using port 8080 and try again.\n";
        closesocket(server); WSACleanup(); return 1;
    }
    cout<<"SkyBook is running at http://localhost:8080\nPress Ctrl+C to stop the server.\n";
    while(true) { SOCKET client=accept(server,nullptr,nullptr); if(client==INVALID_SOCKET) continue; serveClient(client); }
    closesocket(server); WSACleanup(); return 0;
}
