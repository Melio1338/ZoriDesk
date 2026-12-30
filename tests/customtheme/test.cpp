#include <cassert>
#include "config.h"
#include "customtheme.h"

int main(){
 using namespace CustomTheme;
 for(auto& base:themes){
  assert(parse(example(base),cached));
  auto t=apply(themes[0]);
  for(auto& e:entries)assert(t.*e.member==base.*e.member);
  assert(t.light==base.light);
 }
 assert(parse("\xef\xbb\xbf /* комментарий */ :root { --accent: #A0f; --text:#090807; --accent: /*c*/ #D4e; --light:1 }",cached));
 auto custom=apply(themes[0]);
 assert(custom.accent==0xdd44ee&&custom.ink==0x090807&&custom.light);
 assert(custom.dash==themes[0].dash&&apply(themes[1]).dash==themes[1].dash);
 for(auto invalid:{"",":root{}",":root{--invalid:#123}",":root{--text:#AAA;--light:2}",
    ":root{--accent:#ABCDEF0}",":root{--accent: #abcd}",":root{--accent:#0gx}",
    ":root{--accent: url(https://example.invalid)}",":root {--panel:#aaa} body{}",
    ":root{ --text:#aaa; /*",":root{ --light: 1 ","@import 'other.css';:root{--text:#fff}"}){
  assert(!parse(invalid,cached));assert(apply(themes[0]).accent==0xdd44ee);
 }
 assert(!parse(std::string(limit+1,' '),cached));
 assert(!parse(std::string(":root{--text:#aaa}")+char(0),cached));
 wchar_t folder[MAX_PATH]{},suffix[40]{};GUID guid{};
 assert(GetTempPathW(MAX_PATH,folder)&&SUCCEEDED(CoCreateGuid(&guid))&&StringFromGUID2(guid,suffix,40));
 auto dir=std::wstring(folder)+L"ZoriDesk тема "+suffix;
 assert(CreateDirectoryW(dir.c_str(),nullptr));
 settingsPath=dir+L"\\settings.ini";
 assert(path()==dir+L"\\theme.css");
 assert(!reload()&&apply(themes[0]).accent==themes[0].accent);
 prefs.theme=1;
 assert(ensure()&&reload());
 assert(apply(themes[0]).accent==themes[1].accent);
 prefs.theme=0;assert(ensure()&&reload()); // Existing file must not be replaced.
 assert(apply(themes[0]).accent==themes[1].accent);
 assert(DeleteFileW(path().c_str()));
 assert(apply(themes[0]).accent==themes[1].accent); // No filesystem access in render path.
 assert(!reload()&&apply(themes[0]).accent==themes[0].accent);
 assert(RemoveDirectoryW(dir.c_str()));
 std::puts("PASS: theme round trips, CSS colors, comments, duplicates, fallback, invalid input, cached reads, Unicode paths");
}
