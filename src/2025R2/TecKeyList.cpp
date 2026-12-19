#define WIN32_LEAN_AND_MEAN
#include <windows.h>
extern "C" {
__declspec(dllimport) void TecUtilLockOn();
__declspec(dllimport) void TecUtilLockOff();
__declspec(dllimport) void* TecUtilAddOnRegister(int,const char*,const char*,const char*);
__declspec(dllimport) char TecUtilStateChangeAddCallback(void (*)(int,__int64));
}
typedef void* W;
typedef W (*Method)(W);
typedef W (*Cast)(W,W);
typedef bool (*Enabled)(W);
typedef int (*Count)(W);
typedef void (*Style)(W,W);
static W (*findWin)(UINT_PTR);
static W (*applicationStyle)();
static Method nextWidget,windowOf,styleOf;
static Cast asType;
static Enabled enabled;
static Count count;
static Style setStyle;
static W listType,menuType;
static UINT_PTR timer;
static bool finishing;
static W mainStyle(HWND hwnd){
 HWND owner=GetAncestor(hwnd,GA_ROOTOWNER);
 W mainWindow=owner?findWin((UINT_PTR)owner):NULL;
 if(!mainWindow)return NULL;
 W p=nextWidget(mainWindow);
 for(int n=0;p&&p!=mainWindow&&n<1800;n++,p=nextWidget(p)){
  if(windowOf(p)==mainWindow&&asType(menuType,p))return styleOf(p);
 }
 return NULL;
}
struct Pair{const wchar_t *en,*zh;};
static const Pair titles[]={
{L"Load Data",L"\u52a0\u8f7d\u6570\u636e"},
{L"Open Layout",L"\u6253\u5f00\u5e03\u5c40"},
{L"Save Layout As",L"\u5e03\u5c40\u53e6\u5b58\u4e3a"},
{L"Save Layout",L"\u4fdd\u5b58\u5e03\u5c40"},
{L"Write Data",L"\u5199\u51fa\u6570\u636e"},
{L"Save Animation File As",L"\u52a8\u753b\u6587\u4ef6\u53e6\u5b58\u4e3a"},
{L"Open Animation File",L"\u6253\u5f00\u52a8\u753b\u6587\u4ef6"},
{L"Save Frame Style",L"\u4fdd\u5b58\u56fe\u5e27\u6837\u5f0f"},
{L"Load Frame Style",L"\u52a0\u8f7d\u56fe\u5e27\u6837\u5f0f"},
{L"Play Macro/Script",L"\u8fd0\u884c\u5b8f\u6216\u811a\u672c"},
{L"Record Macro",L"\u5f55\u5236\u5b8f"},
{L"Load Settings",L"\u52a0\u8f7d\u8bbe\u7f6e"},
{L"Save Settings",L"\u4fdd\u5b58\u8bbe\u7f6e"},
{L"Export",L"\u5bfc\u51fa"},
{L"Save Color Map",L"\u4fdd\u5b58\u8272\u6807"},
{L"Load Color Map",L"\u52a0\u8f7d\u8272\u6807"},
{L"Select File",L"\u9009\u62e9\u6587\u4ef6"},
{L"Export File",L"\u5bfc\u51fa\u6587\u4ef6"},
{L"Load Macro File",L"\u52a0\u8f7d\u5b8f\u6587\u4ef6"},
{L"Open Macro File",L"\u6253\u5f00\u5b8f\u6587\u4ef6"},
{L"Save Macro File",L"\u4fdd\u5b58\u5b8f\u6587\u4ef6"},
{L"Open Data File",L"\u6253\u5f00\u6570\u636e\u6587\u4ef6"}
};
static const Pair buttons[]={
{L"Open",L"\u6253\u5f00"},
{L"&Open",L"\u6253\u5f00(&O)"},
{L"Save",L"\u4fdd\u5b58"},
{L"&Save",L"\u4fdd\u5b58(&S)"},
{L"Help",L"\u5e2e\u52a9"},
{L"&Help",L"\u5e2e\u52a9(&H)"},
{L"Data override",L"\u8986\u76d6\u6570\u636e"},
{L"&Data override",L"\u8986\u76d6\u6570\u636e(&D)"},
{L"Cancel",L"\u53d6\u6d88"}
};
static BOOL CALLBACK nativeButton(HWND button,LPARAM){
 wchar_t name[50];
 if(GetClassNameW(button,name,50)&&!lstrcmpiW(name,L"Button")&&GetWindowTextW(button,name,50))
  for(const auto &pair:buttons)if(!lstrcmpW(name,pair.en)){SetWindowTextW(button,pair.zh);break;}
 return TRUE;
}
static W qlabel,qedit;
static Cast objectName,labelGet,editGet;
static const wchar_t* (*utf)(W);
static void (*release)(W);
static Enabled readOnly;
static Style labelSet,editSet;
static W (*makeText)(W,const wchar_t*,int);
static bool named(W o,const wchar_t* id){
 W s=0;objectName(o,&s);if(!s)return false;
 bool result=!lstrcmpW(utf(&s),id);release(&s);return result;
}
static void put(W w,Style set,const wchar_t *text){
 W s=0;makeText(&s,text,-1);if(s){set(w,&s);release(&s);}
}
static const Pair messages[]={
 {L"License roaming is not allowed on single-user licenses.",L"\u5355\u7528\u6237\u8bb8\u53ef\u8bc1\u4e0d\u652f\u6301\u6f2b\u6e38\u3002"},
 {L"License roaming is disabled on your network license.",L"\u5f53\u524d\u7f51\u7edc\u8bb8\u53ef\u8bc1\u5df2\u7981\u7528\u6f2b\u6e38\u3002"},
 {L"License roaming is not allowed because you are not connected to the license server.",L"\u5c1a\u672a\u8fde\u63a5\u8bb8\u53ef\u670d\u52a1\u5668\uff0c\u65e0\u6cd5\u4f7f\u7528\u8bb8\u53ef\u8bc1\u6f2b\u6e38\u3002"},
 {L"Roaming is active",L"\u6f2b\u6e38\u5df2\u542f\u7528"}
};
static void localizeInfo(W w,bool zh){
 W p=nextWidget(w);
 for(int n=0;p&&p!=w&&n<100;n++,p=nextWidget(p)){
   if(windowOf(p)!=w)continue;
   if(asType(qedit,p)&&named(p,L"roamingMessage")&&readOnly(p)){
    W s=0;editGet(p,&s);if(!s)continue;
    const wchar_t* in=utf(&s);
    for(const auto& m:messages){
     if(!lstrcmpW(in,zh?m.en:m.zh)){
       put(p,editSet,zh?m.zh:m.en);break;
     }
    }
    release(&s);
   }else if(asType(qlabel,p)&&named(p,L"roamingStatement")){
    W s=0;labelGet(p,&s);if(!s)continue;
    const wchar_t* in=utf(&s);
    const wchar_t* prefix=zh?L"Max roam: ":L"\u6700\u957f\u6f2b\u6e38\u65f6\u95f4\uff1a";
    int i=0;while(prefix[i]&&in[i]==prefix[i])i++;
    if(!prefix[i]){
     int first=i;while(in[i]>='0'&&in[i]<='9'&&i-first<7)i++;
     if(i>first&&((zh&&(!lstrcmpW(in+i,L" days")||!lstrcmpW(in+i,L" day")))||(!zh&&!lstrcmpW(in+i,L" \u5929")))){
      wchar_t buf[50];lstrcpyW(buf,zh?L"\u6700\u957f\u6f2b\u6e38\u65f6\u95f4\uff1a":L"Max roam: ");
      int at=lstrlenW(buf);for(int j=first;j<i;j++)buf[at++]=((const volatile wchar_t*)in)[j];buf[at]=0;
      lstrcatW(buf,zh?L" \u5929":((i-first==1&&in[first]=='1')?L" day":L" days"));
      put(p,labelSet,buf);
     }
    }
    release(&s);
   }
 }
}
static BOOL CALLBACK visit(HWND hwnd,LPARAM reset){
 if(!IsWindowVisible(hwnd)&&!reset)return TRUE;
 wchar_t title[100];
 if(!GetWindowTextW(hwnd,title,100))return TRUE;
 if(!reset){
  wchar_t cls[32];
  if(GetClassNameW(hwnd,cls,32)&&!lstrcmpW(cls,L"#32770")){
   for(const auto &pair:titles)if(!lstrcmpiW(title,pair.en)){
    W ui=mainStyle(hwnd);
    if(ui&&ui!=applicationStyle()){
      SetWindowTextW(hwnd,pair.zh);
      EnumChildWindows(hwnd,nativeButton,0);
    }
    break;
   }
   return TRUE;
  }
 }
 bool roamZh=!lstrcmpW(title,L"\u8bb8\u53ef\u8bc1\u6f2b\u6e38");
 if(roamZh||!lstrcmpW(title,L"License Roaming")){
  W w=findWin((UINT_PTR)hwnd);if(w)localizeInfo(w,roamZh&&!reset);
  return TRUE;
 }
 bool functions=!lstrcmpW(title,L"\x9009\x62e9\x8ba1\x7b97\x51fd\x6570")||!lstrcmpW(title,L"Select Function");
 bool fea=!lstrcmpW(title,L"\x6709\x9650\x5143\x540e\x5904\x7406")||!lstrcmpW(title,L"FEA Post-Processing");
 if(!fea&&!functions&&lstrcmpW(title,L"\x5173\x952e\x5e27\x52a8\x753b")&&lstrcmpW(title,L"Key Frame Animation"))return TRUE;
 W w=findWin((UINT_PTR)hwnd);if(!w)return TRUE;
 W list=0,bar=0;
 W p=nextWidget(w);
 for(int n=0;p&&p!=w&&n<256;n++,p=nextWidget(p)){
  if(windowOf(p)!=w)continue;
  if(asType(listType,p)&&(!fea||(!list&&count(p)==3&&named(p,L"14"))))list=p;
  if(asType(menuType,p))bar=p;
 }
 if(!list||(!bar&&!functions&&!fea))return TRUE;
 W current=styleOf(list),standard=applicationStyle(),localized=bar?styleOf(bar):mainStyle(hwnd);
 bool empty=fea?(count(list)==3):functions?(count(list)>20):(!enabled(list)&&count(list)==1);
 if(reset||!empty||!localized||standard==localized){
  if(current!=standard)setStyle(list,0);
 }else if(current==standard)setStyle(list,localized);
 return TRUE;
}
static void CALLBACK tick(HWND,UINT,UINT_PTR, DWORD){
 if(!finishing)EnumThreadWindows(GetCurrentThreadId(),visit,0);
}
static void changed(int s,__int64){
 if(s==15&&timer){finishing=true;KillTimer(NULL,timer);timer=0;EnumThreadWindows(GetCurrentThreadId(),visit,1);}
}
static bool bindApi(){
 HMODULE w=GetModuleHandleW(L"Qt5Widgets.dll"),c=GetModuleHandleW(L"Qt5Core.dll");
 if(!w||!c)return false;
 typedef const char* (*Version)();
 Version version=(Version)GetProcAddress(c,"qVersion");
 if(!version||lstrcmpA(version(),"5.15.2"))return false;
 #define API(m,f,n) if(!((f)=reinterpret_cast<decltype(f)>(GetProcAddress((m),(n)))))return false
 API(c,objectName,"?objectName@QObject@@QEBA?AVQString@@XZ");
 API(c,utf,"?utf16@QString@@QEBAPEBGXZ");
 API(c,release,"??1QString@@QEAA@XZ");
 API(c,makeText,"?fromUtf16@QString@@SA?AV1@PEBGH@Z");
 API(w,qlabel,"?staticMetaObject@QLabel@@2UQMetaObject@@B");
 API(w,qedit,"?staticMetaObject@QTextEdit@@2UQMetaObject@@B");
 API(w,labelSet,"?setText@QLabel@@QEAAXAEBVQString@@@Z");
 API(w,labelGet,"?text@QLabel@@QEBA?AVQString@@XZ");
 API(w,editSet,"?setPlainText@QTextEdit@@QEAAXAEBVQString@@@Z");
 API(w,editGet,"?toPlainText@QTextEdit@@QEBA?AVQString@@XZ");
 API(w,readOnly,"?isReadOnly@QTextEdit@@QEBA_NXZ");
 API(c,asType,"?cast@QMetaObject@@QEBAPEAVQObject@@PEAV2@@Z");
 API(w,findWin,"?find@QWidget@@SAPEAV1@_K@Z");
 API(w,nextWidget,"?nextInFocusChain@QWidget@@QEBAPEAV1@XZ");
 API(w,windowOf,"?window@QWidget@@QEBAPEAV1@XZ");
 API(w,styleOf,"?style@QWidget@@QEBAPEAVQStyle@@XZ");
 API(w,setStyle,"?setStyle@QWidget@@QEAAXPEAVQStyle@@@Z");
 API(w,applicationStyle,"?style@QApplication@@SAPEAVQStyle@@XZ");
 API(w,enabled,"?isEnabled@QWidget@@QEBA_NXZ");
 API(w,count,"?count@QListWidget@@QEBAHXZ");
 API(w,listType,"?staticMetaObject@QListWidget@@2UQMetaObject@@B");
 API(w,menuType,"?staticMetaObject@QMenuBar@@2UQMetaObject@@B");
 return true;
}
extern "C" __declspec(dllexport) void InitTecAddOn113(){
 TecUtilLockOn();
 void* addon=TecUtilAddOnRegister(110,"Keyframe List Language","1.3","Local Tools");
 if(addon&&bindApi()&&TecUtilStateChangeAddCallback(changed)) timer=SetTimer(NULL,0,250,tick);
 TecUtilLockOff();
}
