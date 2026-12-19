#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <QApplication>
#include <QProxyStyle>
#include <QStyleOption>
#include <QPainter>
#include <QMenu>
#include <QMenuBar>
#include <QToolTip>
#include <QHelpEvent>
#include <QDockWidget>
#include <QDialog>
#include <QLabel>
#include <QPointer>
#include <QComboBox>
#include <QTabBar>
#include <QHeaderView>
#include <QAbstractButton>
#include <QToolButton>
#include <QGroupBox>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QThread>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QSet>
#include <QStyledItemDelegate>
#include <QLineEdit>
#include <QTableView>
#include <QPaintEvent>
#include <QAction>
#include <QTreeView>
#include <QToolBar>
#include <QAbstractItemView>
extern "C" {
typedef void *Addon;
__declspec(dllimport) void TecUtilLockOn();
__declspec(dllimport) void TecUtilLockOff();
__declspec(dllimport) void TecUtilLockStart(Addon);
__declspec(dllimport) void TecUtilLockFinish(Addon);
__declspec(dllimport) Addon TecUtilAddOnRegister(int,const char*,const char*,const char*);
__declspec(dllimport) char TecUtilOnIdleQueueAddCallback(void (*)(int64_t),int64_t);
__declspec(dllimport) char TecUtilMenuAddOption(const char*,const char*,char,void (*)());
__declspec(dllimport) char TecUtilMacroAddCommandCallback(const char*,char (*)(char*,char**));
__declspec(dllimport) char *TecUtilStringAlloc(int,const char*);
}
extern "C" IMAGE_DOS_HEADER __ImageBase;
static QString baseDir(){
 wchar_t path[32768]={};
 GetModuleFileNameW((HMODULE)&__ImageBase,path,32768);
 return QFileInfo(QString::fromWCharArray(path)).absolutePath();
}
static bool supported(){
 wchar_t file[MAX_PATH]; DWORD ignored=0;
 if(!GetModuleFileNameW(NULL,file,MAX_PATH)||strcmp(qVersion(),"5.15.2"))return false;
 DWORD size=GetFileVersionInfoSizeW(file,&ignored);
 QByteArray bytes(int(size),0);VS_FIXEDFILEINFO* info=nullptr;UINT len=0;
 return size&&GetFileVersionInfoW(file,0,size,bytes.data()) &&
  VerQueryValueW(bytes.data(),L"\\",(void**)&info,&len)&&len>=sizeof(*info)&&
  info->dwFileVersionMS==MAKELONG(2,2025)&&info->dwFileVersionLS==16405;
}
static QString norm(QString s){
 s=s.replace("&&"," ").remove('&').simplified().toLower();
 while(s.endsWith('.')||s.endsWith("…")||s.endsWith(':'))s.chop(1);
 return s.trimmed();
}
struct Words{
 QHash<QString,QString> labels;
 bool load(){
  labels.clear();
  QFile f(baseDir()+"/zh.tsv"); if(!f.open(QFile::ReadOnly))return false;
  while(!f.atEnd()){
   auto line=QString::fromUtf8(f.readLine()).trimmed();auto at=line.indexOf('\t');
   if(at>0)labels[norm(line.left(at))]=line.mid(at+1);
  }
  if(labels.size()<100)return false;
  // 用户覆盖项：一行一个英文原文=译名，重新切换到中文时生效。
  QFile user(baseDir()+"/我的翻译.txt");
  if(user.open(QFile::ReadOnly)){
   while(!user.atEnd()){
    QString row=QString::fromUtf8(user.readLine()).remove(QChar(0xfeff)).trimmed();
    if(row.isEmpty()||row.startsWith('#'))continue;
    int eq=row.indexOf('=');
    if(eq>0&&eq+1<row.size()&&!row.mid(eq+1).trimmed().isEmpty())
      labels[norm(row.left(eq))]=row.mid(eq+1).trimmed();
   }
  }
  return true;
 }
 QString trText(const QString &s,bool key=false) const {
  if(s.isEmpty()||s.size()>2000)return s;
  auto a=s.section('\t',0,0);auto k=norm(a);
  auto v=labels.value(k);
  if(!key&&k=="float"&&v=="浮动")v="浮点数";
  if(v.isEmpty()){
   static const QRegularExpression pattern("^(show group|group|slice group|contour group|iso-surface group|color map|level|value|point|edge|axis|zone) (\\d+)$");
   auto m=pattern.match(k);if(m.hasMatch()&&labels.contains(m.captured(1)))v=labels.value(m.captured(1))+" "+m.captured(2);
  }
  if(v.isEmpty()){
   static const QRegularExpression axis("^(show|draw) ([xyz][1-5]?)[- ]axis$");
   auto m=axis.match(k);
   if(m.hasMatch())v="显示 "+m.captured(2).toUpper()+" 轴";
  }
  if(v.isEmpty()){
   static const QRegularExpression line("^(c[1-8]: )unassigned$");
   auto m=line.match(k);if(m.hasMatch())v=m.captured(1).toUpper()+"未指定";
  }
  if(v.isEmpty()){
   static const QRegularExpression stride("^([ijk]) skip=(\\d+)$"),dist("^distance=(\\d+)$"),axisValue("^([xyz][1-5]?)-axis value$");
   auto m=stride.match(k);
   if(m.hasMatch())return m.captured(1).toUpper()+" 间隔="+m.captured(2);
   m=dist.match(k);if(m.hasMatch())return "距离="+m.captured(1);
   m=axisValue.match(k);if(m.hasMatch())v=m.captured(1).toUpper()+" 轴值";
  }
  if(v.isEmpty()&&k.startsWith("error analysis requires")){
   static const QRegularExpression counts("error analysis requires (\\d+) solution zones. the current data set has only (\\d+) zone");
   auto m=counts.match(k);if(m.hasMatch())return QString("误差分析需要 %1 个解区域。当前数据集只有 %2 个区域。").arg(m.captured(1),m.captured(2));
  }
  if(v.isEmpty()&&a.startsWith("By: "))return QString("依据：")+s.mid(4);
  if(v.isEmpty())return s;
  int hot=a.indexOf('&');
  if(key&&hot>=0&&hot+1<a.size()&&a[hot+1].isLetter())v+="(&"+a.mid(hot+1,1).toUpper()+")";
  if(a.endsWith("...")||a.endsWith("…"))v+="…";
  if(a.endsWith(':'))v+="：";
  return v+s.mid(a.size());
 }
};
// 只替换 Qt 样式副本内的显示文字。原菜单命令、下拉模型和当前索引保持原样。
static bool dataBox(const QWidget *w){
 for(;w;w=w->parentWidget())if(qobject_cast<const QComboBox*>(w)){
  auto n=w->objectName().toLower();
  return n.contains("variable")||n.contains("colormap_cmb")||n.contains("fontcombo")||n.contains("varcombo")||n.contains("dataset")||n.contains("zonename")||n.contains("colormapname")||n.contains("fontfamily");
 }
 return false;
}
class Display final: public QProxyStyle {
 const Words& words;
 template<class T> void render(ControlElement ce,const QStyleOption* o,QPainter*p,const QWidget*w,bool hot=false)const{
  if(auto so=qstyleoption_cast<const T*>(o)){
   T t=*so;t.text=words.trText(t.text,hot);QProxyStyle::drawControl(ce,&t,p,w);return;
  }
  QProxyStyle::drawControl(ce,o,p,w);
 }
public:
 Display(const Words& d):QProxyStyle(QApplication::style()->objectName()),words(d){}
 void drawControl(ControlElement ce,const QStyleOption*o,QPainter*p,const QWidget*w)const override{
  if(ce==CE_MenuItem||ce==CE_MenuBarItem)return render<QStyleOptionMenuItem>(ce,o,p,w,true);
  if(ce==CE_TabBarTab||ce==CE_TabBarTabLabel)return render<QStyleOptionTab>(ce,o,p,w);
  if(ce==CE_Header||ce==CE_HeaderLabel)return render<QStyleOptionHeader>(ce,o,p,w);
  if(ce==CE_ItemViewItem&&!dataBox(w)){
   if(w&&w->inherits("tecplot::sdk::ui::dialogs::zonestyle::intern::views::StyleTableView")){
    auto t=qstyleoption_cast<const QStyleOptionViewItem*>(o);
    if(!t||t->index.column()<4)return QProxyStyle::drawControl(ce,o,p,w);
   }
   if(auto t=qstyleoption_cast<const QStyleOptionViewItem*>(o)){
    if(w&&w->objectName()=="quickMacroPanel_TreeView"&&t->text!="Language ZH-EN"&&t->text!="Font size")
      return QProxyStyle::drawControl(ce,o,p,w);
   }
   return render<QStyleOptionViewItem>(ce,o,p,w);
  }
  if(ce==CE_ToolButtonLabel)return render<QStyleOptionToolButton>(ce,o,p,w);
  if(ce==CE_ComboBoxLabel&&!dataBox(w)){
   if(auto so=qstyleoption_cast<const QStyleOptionComboBox*>(o)){
    QStyleOptionComboBox t=*so;if(!t.editable)t.currentText=words.trText(t.currentText);
    return QProxyStyle::drawControl(ce,&t,p,w);
   }
  }
  QProxyStyle::drawControl(ce,o,p,w);
 }
 void drawComplexControl(ComplexControl cc,const QStyleOptionComplex*o,QPainter*p,const QWidget*w)const override{
  if(cc==CC_ToolButton)if(auto so=qstyleoption_cast<const QStyleOptionToolButton*>(o)){
   QStyleOptionToolButton t=*so;t.text=words.trText(t.text);return QProxyStyle::drawComplexControl(cc,&t,p,w);
  }
  QProxyStyle::drawComplexControl(cc,o,p,w);
 }
 QSize sizeFromContents(ContentsType ct,const QStyleOption*o,const QSize&sz,const QWidget*w)const override{
  auto res=QProxyStyle::sizeFromContents(ct,o,sz,w);
  if(ct==CT_MenuItem||ct==CT_MenuBarItem){
   auto so=qstyleoption_cast<const QStyleOptionMenuItem*>(o);
   if(so&&so->menuItemType!=QStyleOptionMenuItem::Separator){
    auto a=so->text.section('\t',0,0),b=words.trText(a,true);
    if(b!=a)res.rwidth()+=qMax(0,so->fontMetrics.horizontalAdvance(b.remove('&'))-so->fontMetrics.horizontalAdvance(a.remove('&')))+5;
   }
  }
  if(ct==CT_TabBarTab)if(auto t=qstyleoption_cast<const QStyleOptionTab*>(o)){
   auto v=words.trText(t->text);
   if(t->text!=v)res.setWidth(qMax(res.width(),t->fontMetrics.horizontalAdvance(v)+26));
  }
  if(ct==CT_ToolButton)if(auto t=qstyleoption_cast<const QStyleOptionToolButton*>(o)){
   if(t->toolButtonStyle!=Qt::ToolButtonIconOnly&&t->text!=words.trText(t->text))
    res.rwidth()+=qMax(0,t->fontMetrics.horizontalAdvance(words.trText(t->text))-t->fontMetrics.horizontalAdvance(QString(t->text).remove('&')));
  }
  return res;
 }
};
struct Edit{QPointer<QWidget>w;QByteArray prop;QString before,after;};
struct Styled{QPointer<QWidget>w;QPointer<QStyle>old;};
// Keep Qt's original popup model and its selection. Translate only the painted labels.
class Choices final: public QStyledItemDelegate{
 const Words& d;
public:
 bool formatOnly=false;
 QPointer<QAbstractItemDelegate> original;
 Choices(const Words& words,QAbstractItemView*v):QStyledItemDelegate(v),d(words),original(v->itemDelegate()){}
 QSize sizeHint(const QStyleOptionViewItem&o,const QModelIndex&i)const override{
  if(original)return original->sizeHint(o,i);
  return QStyledItemDelegate::sizeHint(o,i);
 }
 void initStyleOption(QStyleOptionViewItem*o,const QModelIndex&i)const override{
  QStyledItemDelegate::initStyleOption(o,i);
  if(!formatOnly){o->text=d.trText(o->text);return;}
  static const QRegularExpression suffix("^(\\s*\\d+\\s*:.*\\s+-\\s+)(Best Float|Best|Float|Integer|Exponent)(\\s*.*)$");
  auto m=suffix.match(o->text);
  if(m.hasMatch())o->text=m.captured(1)+d.trText(m.captured(2))+m.captured(3);
 }
};
struct Popup{QPointer<QAbstractItemView> view;QPointer<QAbstractItemDelegate> previous;QPointer<Choices> replacement;};
static Addon id;
class Language final: public QObject{
 Words words;Display *style=nullptr;bool busy=false;
 QVector<Edit> edits;QVector<Styled> styles;
 QTimer watch;
 QVector<Popup> popups;
 void popup(QAbstractItemView*v){
  if(!v||dataBox(v)||dynamic_cast<Choices*>(v->itemDelegate()))return;
  auto combo=v->parentWidget();
  while(combo&&!combo->inherits("QComboBox"))combo=combo->parentWidget();
  if(!combo)return;
  auto model=v->model();if(!model||model->rowCount()>256)return;
  bool changed=false;
  for(int i=0;i<model->rowCount();++i){
   auto a=model->index(i,0).data().toString();
   if(words.trText(a)!=a){changed=true;break;}
  }
  if(!changed)return;
  auto replacement=new Choices(words,v);
  popups.append({v,v->itemDelegate(),replacement});
  v->setItemDelegate(replacement);
 }
 void edit(QWidget*w,const char*name){
  QString a=w->property(name).toString(),b=words.trText(a);
  if(a==b)return;
  edits.append({w,name,a,b});w->setProperty(name,b);
 }
 void polish(QWidget*w){
  if(!w||w->thread()!=thread())return;
  if(auto v=qobject_cast<QAbstractItemView*>(w))if(v->isVisible())popup(v);
  bool dialog=qobject_cast<QDialog*>(w->window());
  bool dock=qobject_cast<QDockWidget*>(w)||w->window()->inherits("MainWindow");
  bool menu=w->inherits("QMenu")||w->inherits("QMenuBar");
  bool list=w->inherits("QComboBoxListView")||w->inherits("QComboBoxTreeView");
  bool view=w->inherits("QAbstractItemView")&&w->objectName()=="quickMacroPanel_TreeView";
  if(w->inherits("tecplot::tecgui::TecGUIList")&&(w->objectName()=="12"||w->objectName()=="24")){
   auto v=qobject_cast<QAbstractItemView*>(w);
   if(v&&v->isVisible()&&v->itemDelegate()&&!dynamic_cast<Choices*>(v->itemDelegate())&&v->model()){
    auto first=v->model()->index(0,0).data().toString();
    if(first.contains(':')&&first.contains(" - ")&&(first.endsWith("Best")||w->window()->windowTitle()==words.trText("Write Data As Text File")||w->window()->windowTitle()==words.trText("Change Format"))){
     auto change=new Choices(words,v);change->formatOnly=true;
     popups.append({v,v->itemDelegate(),change});v->setItemDelegate(change);
    }
   }
  }
  if(menu||list||view||w->inherits("tecplot::sdk::ui::dialogs::zonestyle::intern::views::StyleTableView")||w->inherits("QToolButton")||w->inherits("QTabBar")||w->inherits("QHeaderView")||w->inherits("QComboBox")){
   if(w->style()!=style&&!dataBox(w)&&!w->testAttribute(Qt::WA_StyleSheet)){
    styles.append({w,w->testAttribute(Qt::WA_SetStyle)?w->style():nullptr});
    w->setStyle(style);w->updateGeometry();w->update();
   }
  }
  if(dialog||dock||w->window()->windowType()==Qt::Popup||w->window()->windowType()==Qt::Tool){
   if(qobject_cast<QDialog*>(w)||qobject_cast<QDockWidget*>(w))edit(w,"windowTitle");
   if(qobject_cast<QLabel*>(w)|| (qobject_cast<QAbstractButton*>(w)&&!qobject_cast<QToolButton*>(w))){
    if(!w->objectName().contains("Value_Static")&&!w->objectName().contains("FileName"))edit(w,"text");
   }
   if(qobject_cast<QGroupBox*>(w))edit(w,"title");
  }
 }
 // Tecplot 的区域样式表自绘表头。只重绘可见列标题，单元值和模型保持原样。
 bool headerPaint(QWidget*w,QEvent*e){
  auto h=qobject_cast<QHeaderView*>(w->parentWidget());
  if(!h||h->orientation()!=Qt::Horizontal||h->viewport()!=w||!h->inherits("tecplot::sdk::ui::dialogs::uicontrols::TableColumnHeader"))return false;
  QCoreApplication::sendEvent(w,e);
  QPainter p(w);if(!p.isActive())return true;
  for(int j=0;j<h->count();j++){
   int i=h->logicalIndex(j);
   QRect r(h->sectionViewportPosition(i),0,h->sectionSize(i)-1,h->height());
   if(r.width()<3||!r.intersects(w->rect()))continue;
   auto src=h->model()->headerData(i,Qt::Horizontal).toString();
   auto zh=words.trText(src);
   if(src==zh)continue;
   auto bg=h->model()->headerData(i,Qt::Horizontal,Qt::BackgroundRole).value<QBrush>();
   if(bg.style()==Qt::NoBrush)bg=QBrush(QColor(i<4?"#385799":"#226e25"));
   p.fillRect(r,bg);p.setPen(Qt::white);
   if(zh.size()==4&&p.fontMetrics().horizontalAdvance(zh)>r.width()-2)zh.insert(2,'\n');
   p.drawText(r.adjusted(1,0,-1,0),Qt::AlignCenter|Qt::TextWrapAnywhere,zh);
  }
  return true;
 }
 // 仅重绘区域样式表中明确的枚举列。保留原始模型、委托、编辑器、行名和选中状态。
 bool zoneValues(QTableView*table,QWidget*w,QPaintEvent*e){
  if(!table||table->viewport()!=w||!table->model())return false;
  QCoreApplication::sendEvent(w,e);
  auto model=table->model();if(!model)return true;
  static const QSet<QString> columns={"mesh type","line pattern","contour type","flood by","lines by",
    "vector type","head style","symbol shape","fill mode","edge type","i-index border","j-index border",
    "k-index border","points to plot","surfaces to plot","lighting effect","curve type","curve setting","symbol spacing","error bar type",
    "error bar spacing","bar direction","varying index","sort","show in legend","error bar variable"};
  auto area=e->rect().intersected(w->rect());
  int first=table->rowAt(area.top());
  if(first<0)return true;
  QPainter p(w);if(!p.isActive())return true;
  auto pal=table->palette();
  TecUtilLockStart(id);
  for(int col=3;col<model->columnCount();++col){
   if(table->isColumnHidden(col)||!columns.contains(norm(model->headerData(col,Qt::Horizontal).toString())))continue;
   for(int y=area.top();y<=area.bottom();){
    int row=table->rowAt(y);if(row<0)break;
    auto index=model->index(row,col);
    auto r=table->visualRect(index);if(r.bottom()<y-1)break;
    y=qMax(y+1,table->rowViewportPosition(row)+table->rowHeight(row));
    if(!r.intersects(area)||!index.isValid())continue;
    auto src=index.data(Qt::DisplayRole).toString();
    if(norm(model->headerData(col,Qt::Horizontal).toString())=="error bar variable"&&src!="<Undef>")continue;
    auto zh=words.trText(src);
    if(src==zh)continue;
    auto sel=table->selectionModel();
    bool selected=sel&&sel->isSelected(index);
    auto group=(index.flags()&Qt::ItemIsEnabled)?QPalette::Active:QPalette::Disabled;
    auto bg=selected?QPalette::Highlight:((table->alternatingRowColors()&&row%2)?QPalette::AlternateBase:QPalette::Base);
    p.fillRect(r.adjusted(1,1,-1,-1),pal.brush(group,bg));
    p.setPen(pal.color(group,selected?QPalette::HighlightedText:QPalette::Text));
    auto inner=r.adjusted(3,0,-1,0);
    p.drawText(inner,Qt::AlignLeft|Qt::AlignVCenter,p.fontMetrics().elidedText(zh,Qt::ElideRight,inner.width()));
   }
  }
  TecUtilLockFinish(id);
  return true;
 }
 bool eventFilter(QObject*o,QEvent*e) override{
  if(busy||!enabled||!o->isWidgetType())return false;
  auto w=static_cast<QWidget*>(o);
  QScopedValueRollback<bool> guard(busy,true);

  if(e->type()==QEvent::Paint&&w->parentWidget()&&w->parentWidget()->inherits("tecplot::sdk::ui::dialogs::zonestyle::intern::views::StyleTableView"))
   return zoneValues(qobject_cast<QTableView*>(w->parentWidget()),w,static_cast<QPaintEvent*>(e));
  if(e->type()==QEvent::Paint&&w->parentWidget()&&w->parentWidget()->inherits("QHeaderView"))return headerPaint(w,e);
  if(e->type()==QEvent::Show&&(w->inherits("QDialog")||(w->isWindow()&&w->windowType()==Qt::Popup))){
   QPointer<QWidget> safe=w;QTimer::singleShot(60,this,[this,safe]{auto w=safe.data();if(!w)return;
    if(!enabled||busy)return;
    QScopedValueRollback<bool> guard(busy,true);polish(w);
    for(auto child:w->findChildren<QWidget*>())if(child->isVisible())polish(child);
   });
  }
  if(e->type()==QEvent::WindowTitleChange&&w->inherits("QDialog"))edit(w,"windowTitle");
  if(e->type()==QEvent::ToolTip){
   auto t=w->toolTip();auto zh=words.trText(t);
   if(t!=zh){QToolTip::showText(static_cast<QHelpEvent*>(e)->globalPos(),zh,w);e->accept();return true;}
  }
  if(e->type()==QEvent::Show||e->type()==QEvent::Polish||e->type()==QEvent::ShowToParent)polish(w);
  return false;
 }
 static BOOL CALLBACK native(HWND h,LPARAM ctx){
  DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(pid!=GetCurrentProcessId()||!IsWindowVisible(h))return TRUE;
  wchar_t cls[64]={};GetClassNameW(h,cls,64);if(wcscmp(cls,L"#32770"))return TRUE;
  wchar_t title[256]={};GetWindowTextW(h,title,256);
  auto self=reinterpret_cast<Language*>(ctx);
  QString a=QString::fromWCharArray(title),b=self->words.trText(a);
  if(a!=b&&(FindWindowExW(h,nullptr,L"DirectUIHWND",nullptr)||FindWindowExW(h,nullptr,L"DUIViewWndClassName",nullptr))){
   SetWindowTextW(h,(LPCWSTR)b.utf16());
  }
  return TRUE;
 }
public:
 bool enabled=false;
 Language():QObject(qApp){
  watch.setInterval(350);
  connect(&watch,&QTimer::timeout,this,[this]{EnumWindows(native,(LPARAM)this);});
 }
 bool set(bool on){
  QScopedValueRollback<bool> guard(busy,true);
  if(enabled==on)return true;
  if(on){
   if(!words.load())return false;
   if(!style){style=new Display(words);style->setParent(this);}
   enabled=true;
   auto widgets=QApplication::allWidgets();
   for(auto w:widgets)polish(w);
   qApp->installEventFilter(this);watch.start();
  }else{
   enabled=false;watch.stop();qApp->removeEventFilter(this);
   for(auto it=edits.crbegin();it!=edits.crend();++it)if(it->w&&it->w->property(it->prop).toString()==it->after)it->w->setProperty(it->prop,it->before);
   edits.clear();
   for(auto it=popups.crbegin();it!=popups.crend();++it){
    if(it->view&&it->view->itemDelegate()==it->replacement&&it->previous)it->view->setItemDelegate(it->previous);
    if(it->replacement)delete it->replacement.data();
   }
   popups.clear();
   for(auto it=styles.crbegin();it!=styles.crend();++it)if(it->w&&it->w->style()==style){it->w->setStyle(it->old);it->w->updateGeometry();it->w->update();}
   styles.clear();
  }
  return true;
 }
};

static Language* session=nullptr;
static bool queued=false,wanted=false;
// Remove all native event filters and delegate objects before Tecplot unloads the add-on.
extern "C" __declspec(dllimport) char TecUtilStateChangeAddCallback(void (*)(int,int64_t));
static bool quitting=false;
static void shutdown(){
 quitting=true;
 if(session){
  session->set(false);
  delete session;session=nullptr;
 }
}
static void changed(int state,int64_t){
 if(state==15)shutdown(); // GLOBAL.h StateChange_QuitTecplot in 2025 R2
}
static void run(int64_t){
 if(quitting)return;
 queued=false;
 if(!qApp||QThread::currentThread()!=qApp->thread()||!supported()){
  MessageBoxW(NULL,L"需要 Tecplot 360 EX 2025.2.0.81941 和 Qt 5.15.2。",L"Language",MB_OK);return;
 }
 if(!session){
  session=new Language;
  QObject::connect(qApp,&QCoreApplication::aboutToQuit,session,shutdown);
 }
 if(!session->set(wanted))MessageBoxW(NULL,L"无法读取插件目录中的 zh.tsv 词典。",L"Language",MB_OK);
}
static bool request(bool value){
 wanted=value;
 if(!queued)queued=TecUtilOnIdleQueueAddCallback(run,0)!=0;
 return queued;
}
static void toggle(){TecUtilLockStart(id);request(!wanted);TecUtilLockFinish(id);}
static char command(char*cmd,char**error){
 if(!_stricmp(cmd,"TOGGLE"))return request(!wanted);
 if(!_stricmp(cmd,"EN")||!_stricmp(cmd,"ZH"))return request(!_stricmp(cmd,"ZH"));
 *error=TecUtilStringAlloc(0,"Use ZH, EN or TOGGLE.");return 0;
}
extern "C" __declspec(dllexport) void InitTecAddOn113(){
 TecUtilLockOn();id=TecUtilAddOnRegister(110,"Tecplot Chinese","0.3","Local Tools");
 if(id&&TecUtilStateChangeAddCallback(changed)){TecUtilMacroAddCommandCallback("TecplotChinese",command);TecUtilMenuAddOption("Tools","English / Chinese",0,toggle);}
 TecUtilLockOff();
}
