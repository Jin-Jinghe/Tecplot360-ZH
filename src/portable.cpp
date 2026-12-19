// Windows x64, Qt Widgets 5.12+ or 6.x. Build against the target ADK.
// This is a separate port, not the source of the bundled 2025 R2 DLL.
#include <TecUtil.h>
#include <windows.h>
#include <QApplication>
#include <QCoreApplication>
#include <QString>
#include <QList>
#include <QTimer>
#include <QEvent>
#include <QPointer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QThread>
#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QAbstractButton>
#include <QGroupBox>
#include <QLabel>
#include <QDockWidget>
#include <QDialog>
#include <QTabBar>
#include <QToolBox>
#include <QAbstractItemView>
#include <QLineEdit>
#include <QComboBox>
#include <QVariant>
#include <cstring>

namespace {
using Dict = QHash<QString, QString>;
QString folder() {
    HMODULE mod = nullptr;
    static int anchor;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&anchor), &mod)) return {};
    wchar_t path[32768];
    DWORD n=GetModuleFileNameW(mod,path,32768);
    if (!n || n>=32768) return {};
    return QFileInfo(QString::fromWCharArray(path,int(n))).absolutePath();
}
struct Change {
    QPointer<QObject> obj;
    QByteArray key;
    int index;
    QString before,after;
    QPointer<QWidget> page;
};
class Ui : public QObject {
    Dict words,folded;
    QList<Change> changes;
    QTimer timer;
    bool enabled=false,busy=false;
    bool load() {
        const auto dir=folder();
        if (dir.isEmpty()) return false;
        Dict next;
        for (int file=0; file<=1; ++file) {
            QFile f(dir+(file ? QStringLiteral("/我的翻译.txt") : QStringLiteral("/zh.tsv")));
            if (!f.open(QIODevice::ReadOnly)) { if (!file) return false; continue; }
            while (!f.atEnd()) {
                QString t=QString::fromUtf8(f.readLine()).trimmed();
                if (t.startsWith(QChar(0xfeff))) t.remove(0,1);
                if (t.isEmpty()||t.startsWith('#')) continue;
                int i=int(t.indexOf(file?'=':'\t'));
                if (i<=0) continue;
                auto en=t.left(i).trimmed(),zh=t.mid(i+1).trimmed();
                if (!en.isEmpty() && !zh.isEmpty()) next[en]=zh;
            }
            if (!file && next.isEmpty()) return false;
        }
        words.swap(next);
        folded.clear();
        for (auto it=words.cbegin();it!=words.cend();++it) {
            auto k=it.key().toCaseFolded();
            if (folded.contains(k) && folded[k]!=it.value()) folded[k]=QString();
            else folded[k]=it.value();
        }
        return true;
    }
    QString lookup(const QString& k) const {
        auto v=words.value(k);
        return v.isEmpty()?folded.value(k.toCaseFolded()):v;
    }
    QString translate(const QString& raw,bool mnemonic) const {
        if(raw.isEmpty()||raw.size()>8192||raw.contains(QStringLiteral("中文 / English"))) return {};
        QString k=raw.trimmed(),suffix,shortcut,hot;
        int cut=int(k.indexOf('\t'));
        if(cut>=0){shortcut=k.mid(cut);k.truncate(cut);}
        auto exact=lookup(k);
        if(!exact.isEmpty())return exact+shortcut;
        if(!k.startsWith('<')){
            QString clean;
            for(int i=0;i<k.size();++i) {
                if(k[i]=='&' && i+1<k.size()){
                    if(k.at(i+1)=='&'){clean+='&';++i;continue;}
                    if(mnemonic && hot.isEmpty() && k.at(i+1).isLetterOrNumber())
                        hot=QStringLiteral("(&%1)").arg(k.at(i+1).toUpper());
                    continue;
                }
                clean+=k.at(i);
            }
            k=clean.simplified();
        }
        auto v=lookup(k);
        if(v.isEmpty()){
            if(k.endsWith("...")){k.chop(3);suffix=QStringLiteral("…");}
            else if(k.endsWith(QChar(0x2026))){k.chop(1);suffix=QStringLiteral("…");}
            else if(k.endsWith(':')){k.chop(1);suffix=QStringLiteral("：");}
            v=lookup(k.trimmed());
        }
        if(v.isEmpty())return {};
        return v+hot+suffix+shortcut;
    }
    static QString read(const Change& c) {
        if(!c.obj)return {};
        if(c.index<0)return c.obj->property(c.key.constData()).toString();
        if(auto b=qobject_cast<QTabBar*>(c.obj.data()))
            return c.index<b->count()?b->tabText(c.index):QString();
        if(auto b=qobject_cast<QToolBox*>(c.obj.data()))
            if(c.page && c.index<b->count() && b->widget(c.index)==c.page.data())return b->itemText(c.index);
        return {};
    }
    static void put(const Change& c,const QString& v) {
        if(!c.obj)return;
        if(c.index<0)c.obj->setProperty(c.key.constData(),v);
        else if(auto b=qobject_cast<QTabBar*>(c.obj.data()))b->setTabText(c.index,v);
        else if(auto b=qobject_cast<QToolBox*>(c.obj.data()))b->setItemText(c.index,v);
    }
    void field(QObject* o,const char* key,bool mnemonic=false,int i=-1,QWidget* page=nullptr) {
        if(!o)return;
        Change c{QPointer<QObject>(o),QByteArray(key),i,{}, {},QPointer<QWidget>(page)};
        c.before=read(c);
        c.after=translate(c.before,mnemonic);
        if(c.after.isEmpty()||c.before==c.after)return;
        put(c,c.after);
        if(c.obj && read(c)==c.after)changes.append(c);
    }
    void sweep() {
        if(!enabled||busy||QCoreApplication::closingDown())return;
        busy=true;
        for(int i=int(changes.size())-1;i>=0;--i)
            if(!changes.at(i).obj || read(changes.at(i))!=changes.at(i).after)changes.removeAt(i);
        QList<QPointer<QWidget>> widgets;
        for(auto w:QApplication::allWidgets())if(w->isVisible())widgets.append(QPointer<QWidget>(w));
        for(auto guard:widgets){
            QWidget* w=guard.data();
            if(!w || qobject_cast<QAbstractItemView*>(w) || qobject_cast<QLineEdit*>(w) || qobject_cast<QComboBox*>(w))continue;
            if(qobject_cast<QDialog*>(w)||qobject_cast<QDockWidget*>(w))field(w,"windowTitle");
            if(!guard)continue;
            if(auto m=qobject_cast<QMenu*>(w))field(m,"title",true);
            else if(qobject_cast<QGroupBox*>(w))field(w,"title",true);
            else if(auto label=qobject_cast<QLabel*>(w)){
                if(!label->text().isEmpty() && !label->openExternalLinks())field(w,"text",true);
            }else if(qobject_cast<QAbstractButton*>(w))field(w,"text",true);
            else if(auto b=qobject_cast<QTabBar*>(w)){
                if(!b->isMovable())for(int i=0;guard&&i<b->count();++i)field(b,"tab",true,i);
            }else if(auto b=qobject_cast<QToolBox*>(w)){
                for(int i=0;guard&&i<b->count();++i)field(b,"item",true,i,b->widget(i));
            }
            if(!guard)continue;
            if(qobject_cast<QMenu*>(w)||qobject_cast<QMenuBar*>(w)||qobject_cast<QToolBar*>(w)){
                QList<QPointer<QAction>> actions;
                for(auto a:w->actions())actions.append(QPointer<QAction>(a));
                for(auto a:actions){
                    if(!a||a->isSeparator())continue;
                    field(a.data(),"text",true);
                    if(a)field(a.data(),"toolTip");
                    if(a)field(a.data(),"statusTip");
                }
            }
            if(guard)field(w,"toolTip");
        }
        busy=false;
    }
protected:
    bool eventFilter(QObject*,QEvent* e) override {
        if(enabled&&!busy&&!timer.isActive()&&
           (e->type()==QEvent::Show||e->type()==QEvent::ActionAdded||
            e->type()==QEvent::ActionChanged||e->type()==QEvent::WindowActivate||
            e->type()==QEvent::ToolTipChange||e->type()==QEvent::LayoutRequest))timer.start(35);
        return false;
    }
public:
    explicit Ui(QObject* parent):QObject(parent){
        timer.setSingleShot(true);
        connect(&timer,&QTimer::timeout,this,[this]{sweep();});
    }
    bool active()const{return enabled;}
    bool set(bool on){
        if(busy)return false;
        if(enabled==on)return true;
        if(on){
            if(!load())return false;
            enabled=true;
            qApp->installEventFilter(this);
            timer.start(0);
        }else{
            enabled=false;
            timer.stop();
            qApp->removeEventFilter(this);
            busy=true;
            for(int i=int(changes.size())-1;i>=0;--i){
                const Change c=changes.at(i);
                if(c.obj&&read(c)==c.after)put(c,c.before);
            }
            changes.clear();
            busy=false;
        }
        return true;
    }
};
QPointer<Ui> ui;
Boolean_t command(char* cmd,char** err){
    auto app=qobject_cast<QApplication*>(QCoreApplication::instance());
    if(cmd&&app&&QThread::currentThread()==app->thread()){
        if(!ui)ui=new Ui(qApp);
        const auto c=QByteArray(cmd).trimmed().toUpper();
        if((c=="ZH"||c=="EN"||c=="TOGGLE") &&
           ui->set(c=="ZH"||(c=="TOGGLE"&&!ui->active())))return TRUE;
    }
    if(err){
        const char msg[]="Tecplot Chinese: check the GUI thread, language files and command.";
        *err=TecUtilStringAlloc(int(sizeof(msg)),"Tecplot Chinese");
        if(*err)std::memcpy(*err,msg,sizeof(msg));
    }
    return FALSE;
}
}
EXPORTFROMADDON void InitTecAddOn(void){
    TecUtilLockOn();
    if(std::strcmp(QT_VERSION_STR,qVersion())==0 &&
       TecUtilAddOnRegister(110,"Tecplot Chinese","Portable 1.0","Local Tools"))
        TecUtilMacroAddCommandCallback("TecplotChinese",command);
    TecUtilLockOff();
}
