#include "../../uwp/lab-js.h"
#include <iostream>

int main(){
    using namespace core117::labjs;
    const auto& suite=exercises();
    if(suite.size()!=10)return 1;
    const char* correct[]={
        "function solve(a,b){return a+b;}",
        "function solve(a){var sum=0;for(var i=0;i<a.length;i++)sum+=a[i];return a.length?sum/a.length:0;}",
        "function solve(s){return s===s.split('').reverse().join('');}",
        "function solve(a){var out=[];for(var i=0;i<a.length;i++)if(out.indexOf(a[i])===-1)out.push(a[i]);return out;}",
        "function solve(a){return a.sort(function(x,y){return y.priority-x.priority||(x.name<y.name?-1:x.name>y.name?1:0);}).map(function(x){return x.name;});}",
        "function solve(a){a.sort(function(x,y){return x[0]-y[0];});var out=[];for(var i=0;i<a.length;i++){var p=out[out.length-1];if(p&&a[i][0]<=p[1])p[1]=Math.max(p[1],a[i][1]);else out.push(a[i].slice());}return out;}",
        "function solve(n){if(!n)return 0;var s=n.value,c=n.children||[];for(var i=0;i<c.length;i++)s+=solve(c[i]);return s;}",
        "function solve(a,b){return a[0]<b[0]+b[2]&&a[0]+a[2]>b[0]&&a[1]<b[1]+b[3]&&a[1]+a[3]>b[1];}",
        "function solve(g,s,t){var q=[[s,0]],seen={};seen[s]=true;for(var i=0;i<q.length;i++){var p=q[i];if(p[0]===t)return p[1];for(var j=0;j<g[p[0]].length;j++){var n=g[p[0]][j];if(!seen[n]){seen[n]=true;q.push([n,p[1]+1]);}}}return -1;}",
        "function solve(grid,x,y,moves){var c=0,seen={};function collect(){var k=x+','+y;if(grid[y][x]==='C'&&!seen[k]){seen[k]=true;c++;}}collect();for(var i=0;i<moves.length;i++){var dx=0,dy=0,m=moves[i];if(m==='N')dy=-1;else if(m==='S')dy=1;else if(m==='E')dx=1;else if(m==='W')dx=-1;else continue;var a=x+dx,b=y+dy;if(b<0||b>=grid.length||a<0||a>=grid[b].length||grid[b][a]==='#')continue;x=a;y=b;collect();}return [x,y,c];}"
    };
    for(size_t i=0;i<suite.size();++i){
        auto good=evaluate(suite[i],correct[i]);
        if(good.size()!=suite[i].cases.size())return 2;
        for(auto const& c:good)if(!c.pass){std::cerr<<"Reference "<<i+1<<" failed: "<<c.error<<"\n";return 3;}
        auto bad=evaluate(suite[i],suite[i].buggy);
        bool rejected=false;for(auto const& c:bad)if(!c.pass)rejected=true;
        if(!rejected){std::cerr<<"Buggy fixture passed: "<<i+1<<"\n";return 4;}
    }
    Exercise one={"Timeout","Return 1","",{{"[]","1"}}};
    auto loop=evaluate(one,"function solve(){while(true){}return 1;}");
    if(loop.size()!=1||loop[0].pass||loop[0].error.find("timeout")==std::string::npos){std::cerr<<"Timeout not enforced\n";return 5;}
    auto noHost=evaluate(one,"function solve(){return typeof require==='undefined'&&typeof process==='undefined'&&typeof Duktape==='undefined'?1:0;}");
    if(noHost.size()!=1||!noHost[0].pass){std::cerr<<"Unexpected host binding\n";return 6;}
    auto bad=evaluate(one,"function solve(){return 2;}");
    if(bad.size()!=1||bad[0].pass)return 7;
    auto regexLiteral=evaluate(one,"function solve(){return /a/.test('a')?1:0;}");
    if(regexLiteral.size()!=1||regexLiteral[0].pass)return 8;
    auto regexConstructor=evaluate(one,"function solve(){return new RegExp('a').test('a')?1:0;}");
    if(regexConstructor.size()!=1||regexConstructor[0].pass)return 9;
    auto stringSearch=evaluate(one,"function solve(){'a'.search('a');return 1;}");
    if(stringSearch.size()!=1||stringSearch[0].pass)return 10;
    auto stringMatch=evaluate(one,"function solve(){'a'.match('a');return 1;}");
    if(stringMatch.size()!=1||stringMatch[0].pass)return 11;
    std::cout<<"10 repair fixtures, hidden cases, sandbox and timeout passed\n";
}
