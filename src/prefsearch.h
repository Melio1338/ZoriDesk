#pragma once
// Each match carries the same row number used for keyboard navigation.
struct Destination {int page,row;PCWSTR ru,en,tags;};
inline constexpr Destination indexItems[]={
 {6,1,L"Стиль оболочки",L"Shell layout",L"orbit gnome контур острова compact hyprland"},
 {6,2,L"Меню питания",L"Power menu",L"сон выключение перезагрузка экран shutdown restart sleep fullscreen"},
 {3,1,L"Цветовые темы",L"Color themes",L"палитра тёмная светлая dark light"},
 {2,1,L"Виджеты",L"Widgets",L"музыка плеер часы сеть громкость мониторинг music player clock volume cpu ram"},
 {5,2,L"Нижний док",L"Desktop dock",L"панель задач taskbar"},
 {4,9,L"Край верхней панели",L"Top bar edge",L"обводка рамка линия снизу accent border outline"},
 {4,1,L"Вид верхней панели",L"Top bar layout",L"острова отступы расстояние фон скругление spacing margin radius background"},
 {1,7,L"Переключение окон",L"Window switcher",L"alt tab монитор monitor"},
 {0,7,L"Запуск с Windows",L"Start with Windows",L"автозапуск startup login"},
 {0,8,L"Язык интерфейса",L"Language",L"русский английский english russian"},
 {0,5,L"Анимации",L"Animations",L"движение motion"},
 {0,6,L"Скорость переходов",L"Transition speed",L"анимации animations"},
 {0,4,L"Размытие фона",L"Background blur",L"стекло glass"},
 {0,3,L"Затемнение фона",L"Background dimming",L"яркость"},
 {1,1,L"Высота верхней панели",L"Top bar height",L"размер"},
 {1,2,L"Часы и дата",L"Time and date",L"время календарь clock"},
 {1,4,L"Скрывать панели",L"Hide panels",L"полноэкранный fullscreen"},
 {1,5,L"Панель Windows",L"Windows taskbar",L"системная"},
 {1,6,L"Частота кадров",L"Frame rate",L"fps кадры производительность performance"},
 {3,2,L"Свой файл темы",L"Custom stylesheet",L"css"},
 {5,1,L"Оформление дока",L"Dock finish",L"стекло glass матовый matte острова islands"},
 {5,6,L"Между значками",L"Icon spacing",L"док dock"},
 {5,7,L"Цвет дока",L"Dock color",L"панель tint"},
 {5,10,L"Эффект наведения",L"Hover effect",L"анимация подсветка контур док dock animation lift glow"},
 {5,3,L"Размер значков",L"Icon size",L"иконки док dock"},
 {5,4,L"Отступ дока",L"Dock margin",L"расстояние gap"},
 {5,5,L"Скругление дока",L"Dock corners",L"радиус radius"},
 {5,8,L"Индикаторы приложений",L"App indicators",L"счётчик счетчик число окон окна window count badges"},
 {5,9,L"Форма индикатора",L"Indicator shape",L"точки линии dots"},
 {5,11,L"Кнопка приложений",L"App launcher",L"свой значок картинка image icon"},
 {5,12,L"Предпросмотр окон",L"Window previews",L"миниатюры thumbnails"},
 {6,4,L"Сохранённые профили",L"Saved profiles",L"резервные копии backup"},
 {1,0,L"Мозаика окон",L"Auto tile",L"раскладка tiling hyprland"}
};
inline bool searching=false,tileJump=false;
inline int themeJump=-1;
inline bool containsSetting(PCWSTR text,const wstring& term){
 return FindNLSStringEx(LOCALE_NAME_INVARIANT,FIND_FROMSTART|NORM_IGNORECASE,text,-1,term.c_str(),-1,nullptr,nullptr,nullptr,0)>=0;
}
inline std::wstring searchTerm;
inline int cursor=0;
inline std::vector<int> matches;
inline bool matchesTheme(int index,const std::wstring& term){
 return containsSetting(builtIn(index,false).name,term)||containsSetting(builtIn(index,true).name,term);
}
inline void findSettings(){
 matches.clear();cursor=0;hover=-1;
 auto contains=[](PCWSTR text){return containsSetting(text,searchTerm);};
 for(int i=0;i<int(ARRAYSIZE(indexItems));++i){
  auto& item=indexItems[i];bool theme=false;
  if(item.page==2&&!searchTerm.empty())for(int w=1;w<WCount;w++)if(listed(w)&&contains(widgetNames[w]))theme=true;
  if(item.page==3&&item.row==1&&!searchTerm.empty()){
   for(int t=0;t<themeCount;t++)if(matchesTheme(t,searchTerm)){theme=true;break;}
  }
  if(searchTerm.empty()||theme||contains(item.ru)||contains(item.en)||contains(item.tags))matches.push_back(i);
 }
 redraw();
}
