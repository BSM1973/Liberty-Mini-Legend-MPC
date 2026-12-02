#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <set>
int main(){
 MiniLegend s;
 std::cout<<"parameter\tdisplay\n";
 for(int i=0;i<s.numParams();i++){
  const auto& p=s.param(i);
  if(p.kind!=mpc::Param::Kind::Float&&p.kind!=mpc::Param::Kind::Int)continue;
  std::set<std::string> strings;
  auto sample=[&](float n){
   s.setNormalised(i,n);
   auto v=s.displayText(i);
   if(v.empty()||v.find_first_of("\t\r\n")!=std::string::npos)throw std::runtime_error("invalid numeric text");
   strings.insert(v);
  };
  // Endpoints and 256 interior intervals plus default and zero when in range.
  for(int j=0;j<=256;j++)sample(float(j)/256.f);
  sample(p.toNormalised(p.def));
  if(p.min<=0&&p.max>=0)sample(p.toNormalised(0));
  for(const auto& v:strings)std::cout<<i<<"\t"<<v<<"\n";
  s.set(i,p.def);
 }
 return std::cout?0:1;
}
