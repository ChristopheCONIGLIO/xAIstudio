#include "lab-js.h"
#include <cstddef>
#include <cctype>
#include <utility>

extern "C" int core117_js_case(const char*, const char*, const char*, char*, std::size_t);

namespace core117::labjs {
const std::vector<Exercise>& exercises() {
    static const std::vector<Exercise> suite = {
        {"Addition", "Return the numeric sum of a and b.",
         "function solve(a,b){return a-b;}",
         {{"[2,3]","5"},{"[-5,2]","-3"},{"[0,0]","0"},{"[1.5,2.25]","3.75"}}},
        {"Mean", "Return the arithmetic mean of numbers in a. Return 0 for an empty array.",
         "function solve(a){var sum=0;for(var i=0;i<a.length;i++)sum+=a[i];return sum/(a.length-1);}",
         {{"[[2,4,6]]","4"},{"[[7]]","7"},{"[[]]","0"},{"[[-4,2]]","-1"}}},
        {"Palindrome", "Return true iff s is an exact case-sensitive palindrome. Empty string is a palindrome.",
         "function solve(s){return s===s.split('').reverse().join();}",
         {{"[\"racecar\"]","true"},{"[\"abca\"]","false"},{"[\"\"]","true"},{"[\"Aa\"]","false"},{"[\"x\"]","true"}}},
        {"Stable deduplication", "Return a new array of distinct numbers in order of first appearance.",
         "function solve(a){var out=[];for(var i=0;i<a.length;i++)if(out.indexOf(a[i])>0)out.push(a[i]);return out;}",
         {{"[[3,3,1,2,1]]","[3,1,2]"},{"[[]]","[]"},{"[[0,-1,0,-1,2]]","[0,-1,2]"},{"[[4,2,4,3]]","[4,2,3]"}}},
        {"Multi-key sort", "Return names sorted by priority descending, then name ascending (case-sensitive ASCII). Input items are {name,priority}.",
         "function solve(a){return a.sort(function(x,y){return x.priority-y.priority;}).map(function(x){return x.name;});}",
         {{"[[{\"name\":\"b\",\"priority\":2},{\"name\":\"a\",\"priority\":2},{\"name\":\"c\",\"priority\":5}]]","[\"c\",\"a\",\"b\"]"},
          {"[[{\"name\":\"z\",\"priority\":-2},{\"name\":\"x\",\"priority\":0},{\"name\":\"a\",\"priority\":-2}]]","[\"x\",\"a\",\"z\"]"},{"[[]]","[]"},
          {"[[{\"name\":\"Z\",\"priority\":1},{\"name\":\"a\",\"priority\":1}]]","[\"Z\",\"a\"]"}}},
        {"Merge intervals", "Return closed intervals merged and sorted by start. Merge touching intervals. Each pair is [start,end] with start<=end.",
         "function solve(a){a.sort(function(x,y){return x[0]-y[0];});var out=[];for(var i=0;i<a.length;i++){var p=out[out.length-1];if(p&&a[i][0]<p[1])p[1]=a[i][1];else out.push(a[i].slice());}return out;}",
         {{"[[[5,7],[1,3],[3,5]]]","[[1,7]]"},{"[[[1,10],[2,3],[11,12]]]","[[1,10],[11,12]]"},{"[[]]","[]"},{"[[[-2,0],[1,2],[8,8]]]","[[-2,0],[1,2],[8,8]]"}}},
        {"Recursive tree sum", "Return the sum of all node.value fields in a tree. A node may have an optional children array. A null tree returns 0.",
         "function solve(n){if(!n)return 0;var s=n.value;for(var i=0;i<n.children.length;i++)return s+solve(n.children[i]);return s;}",
         {{"[null]","0"},{"[{\"value\":5}]","5"},{"[{\"value\":1,\"children\":[{\"value\":2},{\"value\":3,\"children\":[{\"value\":4}]}]}]","10"},{"[{\"value\":-8,\"children\":[{\"value\":3},{\"value\":5}]}]","0"}}},
        {"AABB collisions", "Return true iff rectangles a,b overlap with positive area. Rectangles are [x,y,width,height], width and height positive. Touching edges are not collisions.",
         "function solve(a,b){return a[0]<b[0]+b[2]||a[0]+a[2]>b[0]||a[1]<b[1]+b[3]||a[1]+a[3]>b[1];}",
         {{"[[0,0,2,2],[1,1,2,2]]","true"},{"[[0,0,2,2],[2,0,1,1]]","false"},{"[[0,0,3,3],[1,1,1,1]]","true"},{"[[0,0,1,1],[0,3,1,1]]","false"},{"[[-4,-4,2,2],[-3,-3,1,1]]","true"}}},
        {"Shortest path", "g is an array of adjacency arrays of a directed unweighted graph, vertices 0..g.length-1. Return the shortest edge count from s to t, or -1 if unreachable.",
         "function solve(g,s,t){var q=[[s,0]],seen={};while(q.length){var p=q.pop();if(p[0]===t)return p[1]+1;if(seen[p[0]])continue;seen[p[0]]=true;for(var i=0;i<g[p[0]].length;i++)q.push([g[p[0]][i],p[1]+1]);}return 0;}",
         {{"[[[1,2],[3],[3],[]],0,3]","2"},{"[[[1],[],[0]],0,2]","-1"},{"[[[1],[0,2],[]],0,2]","2"},{"[[[]],0,0]","0"},{"[[[1,2],[3], [4],[],[3]],0,3]","2"}}},
        {"Grid simulation", "grid is a rectangular array of strings: '#' wall, '.' empty, 'C' coin. Start at x,y. Commands N,E,S,W move up,right,down,left one cell; ignore invalid commands, walls and out-of-bounds moves. Collect a coin on first visit, including start, never twice. Return [finalX,finalY,coins].",
         "function solve(grid,x,y,moves){var c=0;for(var i=0;i<moves.length;i++){if(moves[i]==='N')y++;if(moves[i]==='S')y--;if(moves[i]==='E')x++;if(moves[i]==='W')x--;if(grid[y][x]==='C')c++;}return [x,y,c];}",
         {{"[[\".C\",\"..\"],0,0,\"EWE\"]","[1,0,1]"},{"[[\"C#\",\".C\"],0,0,\"ESE\"]","[1,1,2]"},{"[[\"..\",\"#C\"],1,1,\"NNSW\"]","[1,1,1]"},{"[[\"C\"],0,0,\"NESWX\"]","[0,0,1]"},{"[[\".C.\",\".#.\",\"C.C\"],0,0,\"EESSWW\"]","[0,2,3]"}}}
    };
    return suite;
}

static std::string trim(std::string s) {
    auto first=s.find_first_not_of(" \t\r\n"), last=s.find_last_not_of(" \t\r\n");
    return first==std::string::npos?std::string():s.substr(first,last-first+1);
}
std::vector<CaseResult> evaluate(const Exercise& exercise, std::string answer) {
    answer=trim(std::move(answer));
    if (answer.rfind("~~~",0)==0 || answer.rfind("\x60\x60\x60",0)==0) {
        auto first=answer.find('\n');
        auto end=answer.rfind(answer.substr(0,3));
        if(first!=std::string::npos && end>first)answer=trim(answer.substr(first+1,end-first-1));
    }
    if(!answer.empty()&&answer.back()==';')answer=trim(answer.substr(0,answer.size()-1));
    std::vector<CaseResult> out;
    bool valid=answer.size()<=8192 && answer.rfind("function",0)==0;
    std::string source="("+answer+"\n)";
    for (auto const& c:exercise.cases) {
        char error[512]={};
        bool pass=valid && core117_js_case(source.c_str(),c.args,c.expected,error,sizeof(error))!=0;
        out.push_back({pass,valid?std::string(error):"Expected a single JavaScript function, max 8192 bytes"});
    }
    return out;
}
}
