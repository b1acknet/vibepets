#include <QtWidgets>
#include <cmath>
#ifdef Q_OS_LINUX
#if QT_CONFIG(xcb)
#include <xcb/xcb.h>
#endif
#endif

QJsonObject dataSet;
QHash<QString,QPainterPath> paths;

// All imported paths consist of a move and a sequence of cubic curves.
QPainterPath curve(QString s) {
    if (paths.contains(s)) return paths.value(s);
    auto a=s.split(QRegularExpression("[MCZ\\s]+"),Qt::SkipEmptyParts);
    QPainterPath p;
    for(int i=0;i<a.size();i+=i?6:2) {
        auto point=[&](int j){return QPointF(a[j].toDouble(),a[j+1].toDouble());};
        if(i) p.cubicTo(point(i),point(i+2),point(i+4));
        else p.moveTo(point(i));
    }
    p.closeSubpath();
    return paths[s]=p;
}

struct Look {
    QStringList keys={"cat","dots","velvet","float","random"};
    QColor color="#895aff";
    int width=100, face=100, size=144;
};

class Portrait : public QWidget {
public:
    Look look;
    QPixmap body,previous;
    QString mood;
    qint64 idleSince=-1;
    QString expression(qint64 now) const {
        if(!mood.isEmpty()) return dataSet["moodFaces"][mood].toString(look.keys[1]);
        if(idleSince>=0){
            if(now-idleSince>=77000) return "closed";
            if(now-idleSince>=67000) return "sleepy";
        }
        return look.keys[1];
    }
    QElapsedTimer age,action,change;
    double angle=0,impact=0;
    bool side=false;
    Portrait(){
        age.start();
        setFixedSize(244,244);
    }
    void apply(const Look &next){
        previous=body;
        change.start();
        look=next;
        mood.clear();
        QString shape=look.keys[0],finish=look.keys[2];
        body=QPixmap(512,480);
        body.fill(look.color);
        QPainter p(&body);
        p.setOpacity(.68);
        p.drawPixmap(body.rect(),QPixmap(":/"+shape+"-"+finish+".webp"));
        p.setOpacity(1);
        QPixmap mask(512,480);
        mask.fill(Qt::transparent);
        QPainter m(&mask);
        m.setRenderHint(QPainter::Antialiasing);
        if(finish=="knit") m.drawPixmap(mask.rect(),QPixmap(":/"+shape+"-knit-mask.png"));
        else {
            m.scale(1.6,1.6);
            m.fillPath(curve(dataSet["outlines"][shape].toString()),Qt::white);
        }
        m.end();
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.drawPixmap(0,0,mask);
        update();
    }
    void react(){
        mood=look.keys[4];
        if(mood=="random"){
            auto list=dataSet["lists"][4].toArray();
            mood=list[QRandomGenerator::global()->bounded(1,int(list.size()))][0].toString();
        }
        action.restart();
    }
    void mousePressEvent(QMouseEvent*) override {react();}
    // Only restrict mouse input. Reshaping the visible window during a
    // repaint exposes unpainted strips while the compositor moves it.
    QRegion lastInput;
    void updateInput(const QRegion &region){
#ifdef Q_OS_LINUX
#if QT_CONFIG(xcb)
        if(region==lastInput || !isVisible())return;
        auto x11=qApp->nativeInterface<QNativeInterface::QX11Application>();
        using Rectangles=xcb_void_cookie_t(*)(xcb_connection_t*,uint8_t,uint8_t,uint8_t,
            xcb_window_t,int16_t,int16_t,uint32_t,const xcb_rectangle_t*);
        static auto setShape=reinterpret_cast<Rectangles>(
            QLibrary::resolve("xcb-shape",0,"xcb_shape_rectangles"));
        if(!x11 || !setShape)return;
        QList<xcb_rectangle_t> rects;
        for(const QRect &r:region)
            rects.append(xcb_rectangle_t{int16_t(r.x()),int16_t(r.y()),
                                         uint16_t(r.width()),uint16_t(r.height())});
        constexpr uint8_t replace=0,input=2,unsorted=0;
        setShape(x11->connection(),replace,input,unsorted,winId(),0,0,rects.size(),rects.constData());
        lastInput=region;
#endif
#endif
        Q_UNUSED(region);
    }
    const QString sleepState="sleeping";
    bool asleep(qint64 now) const {return idleSince>=0 && now-idleSince>=80000;}
    QTransform pose(qint64 now){
        QTransform tr;
        double k=isWindow()?look.size/320.:.53;
        tr.scale(k,k);
        double t=now*.001;
        double u=action.isValid()?action.elapsed()/(mood=="dance"?1800.:1450.):1;
        if(u>=1) mood.clear();
        if(asleep(now))u=std::fmod((now-idleSince-80000)/3800.,1.);
        const QString &state=asleep(now)?sleepState:mood;
        double x=0,y=0,r=angle,s=1,b=impact*(side?-1:1);
        double fade=qMin(1.,change.elapsed()/340.);
        b+=.075*sin(10*fade)*(1-fade);
        QString rest=look.keys[3];
        if(state.isEmpty()){
            if(rest=="float"){y=-6.5*(1-cos(t*1.571));r-=y/6.5;}
            if(rest=="sway") r-=6*sin(t*1.257);
            if(rest=="breathe") b+=.024*sin(t*1.654);
        } else {
            double w=sin(3.14159*u),v=sin(12.566*u);
            if(state=="spin") r+=360*u*u*(3-2*u)-42*v*w;
            if(state=="dance"){r-=13*v;x=-12*v;y=-12*v*v;}
            if(state=="bounce"||state=="joy"){y=-abs(v)*(46-34*u);b+=.09*cos(25*u)*w;}
            if(state=="love") s+=.11*abs(v);
            if(state=="laugh"){y=-9*sin(25*u);r+=3*sin(25*u);}
            if(state=="nod"){b+=.09*abs(v);y=10*abs(v);}
            if(state=="wink") r+=13*w*(1-u)*1.6;
            if(state=="curious") r+=14*w;
            if(state=="surprised") s+=.14*w;
            if(state=="working") x=5*v;
            if(state=="sleeping") b+=.055*w;
        }
        tr.translate(x,y);
        tr.scale(1+b,1-b);
        tr.rotate(r);
        tr.scale(s,s);
        return tr;
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        if(isWindow()){
            p.setCompositionMode(QPainter::CompositionMode_Source);
            p.fillRect(rect(),Qt::transparent);
            p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        }
        p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
        p.translate(width()/2,height()/2);
        const auto now=age.elapsed();
        const double t=now*.001, fade=qMin(1.,change.elapsed()/340.);
        p.setWorldTransform(pose(now),true);
        const QString &state=asleep(now)?sleepState:mood;
        if(isWindow() && qApp->platformName()=="xcb"){
            // Keep transparent margins from stealing clicks on the desktop.
            QTransform tr=p.worldTransform();
            tr.scale(look.width*.01,1);
            tr.translate(-160,-150);
            auto outline=tr.map(curve(dataSet["outlines"][look.keys[0]].toString()));
            QPainterPathStroker stroke;
            stroke.setWidth(10);
            QRegion region(outline.toFillPolygon().toPolygon());
            region+=QRegion(stroke.createStroke(outline).toFillPolygon().toPolygon());
            if(look.keys[0]=="arch") region+=QRegion(tr.mapRect(QRectF(52,116,216,170)).toRect());
            if(!state.isEmpty()) region+=QRegion(p.worldTransform().mapRect(QRectF(83,-170,116,100)).toRect());
            QTransform pixels=QTransform::fromScale(devicePixelRatioF(),devicePixelRatioF());
            updateInput(pixels.map(region));
        }
        p.save();
        p.scale(look.width*.01,1);
        if(fade<1&&!previous.isNull()){
            p.setOpacity(1-fade);
            p.drawPixmap(-160,-150,320,300,previous);
            p.setOpacity(fade);
        }
        p.drawPixmap(-160,-150,320,300,body);
        p.restore();
        if(state=="sleeping"||state=="love"||state=="joy"||state=="dance"){
            p.save();
            if(asleep(now)){
                double phase=std::fmod((now-idleSince-80000)/3800.,1.);
                p.setOpacity(qMin(1.,qMin(phase/.38,(1-phase)/.15)));
                p.translate(-6+16*phase,9-30*phase);
            }
            QFont f=p.font(); f.setPixelSize(46);p.setFont(f);
            p.setPen(state=="love"?QColor("#ff6385"):QColor("#fff3ba"));
            p.drawText(95,-92, state=="sleeping"?"Zz":state=="love"?"♥":"✦");
            p.restore();
        }
        auto place=dataSet["placement"][look.keys[0]];
        auto face=expression(age.elapsed());
        double z=place["scale"].toDouble(1)*look.face*.01;
        bool idle=state.isEmpty()&&look.keys[3]!="still";
        p.translate(idle?8*pow(sin(.483*t),5):0,place["offset"].toDouble());
        p.scale(z*qMin(1.,look.width*.01),z);
        QColor c=look.color;
        QColor ink=(299*c.red()+587*c.green()+114*c.blue()>155000)?"#151515":"#ffffff";
        for(QJsonValue eye:dataSet["eyes"][face].toArray()){
            p.save();
            p.translate(eye["x"].toDouble()-160,eye["y"].toDouble()-150);
            p.scale(eye["flip"].toBool()?-1:1,idle?qMin(1.,.06+abs(fmod(t,6.7)-5)*10):1.);
            auto path=curve(eye["d"].toString());
            if(face=="bright"){
                QPainterPath hole(QPointF(-6,-30));
                hole.quadTo(-3,-14,11,-12);hole.quadTo(-3,-9,-6,6);
                hole.quadTo(-9,-9,-23,-12);hole.quadTo(-9,-14,-6,-30);
                path=path.subtracted(hole);
            }
            QRadialGradient g(-10,-24,70);
            g.setColorAt(0,ink.lighter(160));g.setColorAt(.44,ink);g.setColorAt(1,ink.darker(118));
            p.fillPath(path,g);
            p.restore();
        }
    }
};

struct Motion {
    QPointF pos,velocity;
    double spin=0;
    static QRect arena(QPointF center,const QList<QRect>& screens){
        double best=1e30;
        QRect result;
        for(auto a:screens){
            QPointF near(qBound(double(a.left()),center.x(),double(a.right())),
                         qBound(double(a.top()),center.y(),double(a.bottom())));
            auto d=QLineF(near,center).length();
            if(d<best){best=d;result=a;}
        }
        return result;
    }
    static QPointF constrainDrag(QPointF target, QPointF cursor, QRectF bounds,
                                 const QList<QRect>& screens){
        if(screens.isEmpty())return target;
        QRect a=arena(cursor,screens);
        auto exposed=[&](int x,int y){
            for(auto screen:screens)if(screen.contains(x,y))return false;
            return true;
        };
        int x=qBound(a.left(),qRound(cursor.x()),a.right());
        int y=qBound(a.top(),qRound(cursor.y()),a.bottom());
        if(exposed(a.left()-1,y)) target.rx()=qMax(target.x(),ceil(a.left()-bounds.left()));
        if(exposed(a.right()+1,y)) target.rx()=qMin(target.x(),floor(a.right()+1-bounds.right()));
        if(exposed(x,a.top()-1)) target.ry()=qMax(target.y(),ceil(a.top()-bounds.top()));
        return target;
    }
    static constexpr double gravity=1900;
    bool risingFromBelow=false;
    void launch(QPointF compression, double halfHeight, const QList<QRect>& screens){
        // Spring displacement is measured in pixels, independently on each axis.
        auto kick=[](double distance){return qBound(-2200.,distance*16.,2200.);};
        if(compression.x()!=0)velocity.setX(kick(compression.x()));
        if(compression.y()!=0)velocity.setY(kick(compression.y()));
        risingFromBelow=false;
        if(screens.isEmpty())return;
        const QRect a=arena(pos,screens);
        const double depth=pos.y()+halfHeight-a.bottom();
        if(depth<=0)return;
        const QPoint below(qBound(a.left(),qRound(pos.x()),a.right()),a.bottom()+1);
        for(auto other:screens)if(other.contains(below))return;
        // Clear the floor by just a small fraction of the pet's height.
        double lift=qBound(12.,halfHeight*.3,28.);
        velocity.setY(-std::sqrt(2*gravity*(depth+lift)));
        risingFromBelow=true;
    }
    // An edge shared with a neighbouring work area is a passage.
    int step(double dt,QPointF half,const QList<QRect>& screens){
        velocity.ry()+=gravity*dt;
        pos+=velocity*dt;
        QRect a=arena(pos,screens);
        if(pos.y()+half.y()<=a.bottom() || velocity.y()>=0)risingFromBelow=false;
        int hit=0;
        for(int axis=0;axis<2;axis++){
            double &x=axis?pos.ry():pos.rx(), &v=axis?velocity.ry():velocity.rx();
            double h=axis?half.y():half.x();
            double lo=axis?a.top():a.left(),hi=axis?a.bottom():a.right();
            if(x>=lo+h&&x<=hi-h) continue;
            int dir=x<lo+h?-1:1;
            if(axis && dir>0 && risingFromBelow)continue;
            double edge=dir<0?lo:hi;
            QPoint probe=pos.toPoint();
            (axis?probe.ry():probe.rx())=int(edge)+dir;
            bool open=false;
            for(auto other:screens) if(other.contains(probe)) open=true;
            if(open) continue;
            x=edge-dir*h;
            if(v*dir>85){
                hit|=1<<axis;
                v*=-.58;
                spin=spin*-.6+velocity.x()*.22;
            } else if(v*dir>=0) v=0;
            if(axis&&dir>0){
                velocity.rx()*=exp(-dt*9);
                spin*=exp(-dt*10);
            }
        }
        return hit;
    }
};

class Pet : public Portrait, public Motion {
public:
    QPointF grip,start,last,pointer;
    QPointF compression;
    void dragToPointer(bool moved=false){
        QList<QRect> screens;
        for(auto screen:qApp->screens())screens<<screen->geometry();
        auto tr=pose(age.elapsed());
        tr.scale(look.width*.01,1);
        tr.translate(-160,-150);
        auto bounds=tr.map(curve(dataSet["outlines"][look.keys[0]].toString())).boundingRect();
        // The arch has eyes below its outline.
        if(look.keys[0]=="arch")bounds|=tr.mapRect(QRectF(52,116,216,170));
        const QPointF target=pointer-grip;
        pos=constrainDrag(target,pointer,bounds,screens);
        // Animation and tilt also move the outline. Only pointer travel charges the spring.
        if(moved)compression=pos-target;
        place();
    }
    QElapsedTimer sample,clock;
    bool held=false,dragged=false;
    bool pinned=false,pinGesture=false;
    QSettings &settings;
    void savePin(){
        if(pinned)settings.setValue("pinnedPosition",pos.toPoint());
        else settings.remove("pinnedPosition");
        settings.sync();
    }
    explicit Pet(QSettings &config):settings(config){
        auto flags=Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::WindowDoesNotAcceptFocus;
        if(qApp->platformName()=="xcb") flags|=Qt::X11BypassWindowManagerHint;
        setWindowFlags(flags);
        setAttribute(Qt::WA_TranslucentBackground);
#ifdef Q_OS_MACOS
        setAttribute(Qt::WA_MacAlwaysShowToolWindow);
#endif
        setAttribute(Qt::WA_ShowWithoutActivating);
        setCursor(Qt::OpenHandCursor);
        clock.start();
    }
    using Motion::pos;
    void place(){
        QPoint target=pos.toPoint()-QPoint(width()/2,height()/2);
        if(QWidget::pos()!=target) move(target);
    }
    void mousePressEvent(QMouseEvent *e) override {
        idleSince=-1;
        if(e->button()==Qt::RightButton && (held || pinned)){
            pinned=!pinned;
            pinGesture=held;
            velocity={};spin=0;compression={};risingFromBelow=false;
            if(held){last=pointer;sample.restart();}
            savePin();
            return;
        }
        if(e->button()!=Qt::LeftButton)return;
        pinGesture=false;
        held=true;dragged=false;
        compression={};risingFromBelow=false;
        pointer=start=last=e->globalPosition();
        grip=start-pos;
        velocity={};spin=0;sample.start();
        setCursor(Qt::ClosedHandCursor);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(!held)return;
        auto point=e->globalPosition();
        dragged|=QLineF(point,start).length()>4;
        const bool moved=point!=pointer;
        pointer=point;
        double dt=sample.elapsed()*.001;
        if(dt>=.006){
            auto speed=(point-last)/dt;
            if(QPointF::dotProduct(speed,velocity)<-240000){
                impact=.14;side=true;
                mood="working";action.restart();
            }
            velocity=.45*velocity+.55*speed;
            velocity*=qMin(1.,3000./qMax(1.,QLineF({},velocity).length()));
            last=point;sample.restart();
        }
        dragToPointer(moved);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->buttons()==Qt::NoButton)idleSince=age.elapsed();
        if(!held||e->button()!=Qt::LeftButton)return;
        if(pointer!=e->globalPosition())mouseMoveEvent(e);
        held=false;setCursor(Qt::OpenHandCursor);
        if(pinned){
            velocity={};spin=0;
            savePin();
            if(!dragged && !pinGesture)react();
            return;
        }
        if(sample.elapsed()>85||!dragged)velocity={};
        QList<QRect> screens;
        for(auto screen:qApp->screens())screens<<screen->availableGeometry();
        launch(dragged?compression:QPointF(),look.size*150./320,screens);
        spin=velocity.x()*.62;
        if(!dragged && !pinGesture) react();
    }
    void tick(){
        double elapsed=qMin(.05,clock.restart()*.001);
        impact*=exp(-elapsed*13);
        if(held){
            angle+=(qBound(-50.,velocity.x()*.027,50.)-angle)*elapsed*15;
            if(sample.elapsed()>85)velocity={};
            if(dragged)dragToPointer();
        } else if(pinned){
            angle*=exp(-elapsed*12);
        } else {
            QList<QRect> screens;
            for(auto screen:qApp->screens()) screens<<screen->availableGeometry();
            if(screens.empty())return;
            QPointF half(look.size*look.width/200.,look.size*150./320);
            while(elapsed>0){
                double dt=qMin(.006,elapsed);
                elapsed-=dt;
                int hit=step(dt,half,screens);
                if(hit){impact=.19;side=hit==1;}
                angle=std::remainder(angle+spin*dt,360.);
                spin*=exp(-dt*.9);
                if(abs(spin)<130)angle*=exp(-dt*8);
            }
            place();
        }
        update();
    }
};

int main(int argc,char **argv){
#ifdef Q_OS_LINUX
    if(qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")&&qEnvironmentVariableIsSet("DISPLAY"))
        qputenv("QT_QPA_PLATFORM","xcb");
#endif
    QApplication app(argc,argv);
    app.setApplicationName("VibePets");
    app.setQuitOnLastWindowClosed(false);
    const bool testing=app.arguments().contains("--test");
    const bool verify=app.arguments().size()==3 && app.arguments()[1]=="--test-restore";
    std::unique_ptr<QTemporaryDir> temporary;
    QString folder=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if(testing){
        temporary=std::make_unique<QTemporaryDir>();
        if(!temporary->isValid())return 13;
        folder=temporary->path();
    } else if(verify) folder=app.arguments()[2];
    QSettings settings(folder+"/pet.ini",QSettings::IniFormat);
    QFile file(":/data.json");
    if(!file.open(QIODevice::ReadOnly))return 1;
    dataSet=QJsonDocument::fromJson(file.readAll()).object();
    auto lists=dataSet["lists"].toArray();
    if(!QImageReader::supportedImageFormats().contains("webp")){
        QMessageBox::critical(nullptr,"Vibe Pets","Установите модуль WebP для Qt 6.");
        return 1;
    }
    QDialog editor;
    editor.setWindowTitle("Vibe Pets");
    QVBoxLayout layout(&editor);
    Portrait preview;
    layout.addWidget(&preview,0,Qt::AlignCenter);
    QFormLayout form;
    layout.addLayout(&form);
    QStringList names={"Форма","Глаза","Материал","В покое","По клику","Ширина","Размер глаз","Размер, пикс."};
    QList<QComboBox*> boxes;
    QList<QSlider*> sliders;
    Look saved,draft;
    Pet pet(settings);
    bool active=false,loading=false;
    QPushButton color;
    auto refresh=[&](){
        if(loading)return;
        for(int i=0;i<5;i++)draft.keys[i]=boxes[i]->currentData().toString();
        draft.width=sliders[0]->value();draft.face=sliders[1]->value();draft.size=sliders[2]->value();
        QPixmap swatch(24,16);swatch.fill(draft.color);
        color.setIcon(swatch);color.setText(draft.color.name());
        preview.apply(draft);
    };
    for(int i=0;i<5;i++){
        auto box=new QComboBox;
        for(auto item:lists[i].toArray())box->addItem(item[1].toString(),item[0].toString());
        boxes<<box;
        form.addRow(names[i],box);
        QObject::connect(box,&QComboBox::currentIndexChanged,refresh);
    }
    form.addRow("Цвет",&color);
    QObject::connect(&color,&QPushButton::clicked,[&](){
        auto c=QColorDialog::getColor(draft.color,&editor,"Цвет питомца");
        if(c.isValid()){draft.color=c;refresh();}
    });
    for(int i=0;i<3;i++){
        auto slider=new QSlider(Qt::Horizontal);
        slider->setRange(i==0?75:i==1?65:64,i==2?216:115);
        sliders<<slider;
        auto row=new QHBoxLayout;
        auto value=new QLabel;
        value->setMinimumWidth(32);
        row->addWidget(slider);row->addWidget(value);
        form.addRow(names[i+5],row);
        QObject::connect(slider,&QSlider::valueChanged,[&,value](int n){value->setNum(n);refresh();});
    }
    QHBoxLayout tools;
    layout.addLayout(&tools);
    QPushButton shuffle("Случайный облик"),test("Реакция");
    tools.addWidget(&shuffle);tools.addWidget(&test);
    QObject::connect(&test,&QPushButton::clicked,[&](){preview.react();});
    QObject::connect(&shuffle,&QPushButton::clicked,[&](){
        loading=true;
        auto rng=QRandomGenerator::global();
        for(int i=0;i<3;i++)boxes[i]->setCurrentIndex(rng->bounded(boxes[i]->count()));
        draft.color=QColor::fromHsv(rng->bounded(360),175,240);
        loading=false;refresh();
    });
    QDialogButtonBox buttons(QDialogButtonBox::Cancel);
    auto quit=buttons.addButton("Выйти",QDialogButtonBox::DestructiveRole);
    quit->hide();
    QObject::connect(quit,&QPushButton::clicked,&app,&QApplication::quit);
    auto save=buttons.addButton("Создать",QDialogButtonBox::AcceptRole);
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
    save->setDefault(true);
    layout.addWidget(&buttons);
    QMenu menu;
    QSystemTrayIcon tray;
    tray.setContextMenu(&menu);
    tray.setToolTip("Vibe Pets");
    auto openEditor=[&](){
        if(!editor.isVisible()){
            loading=true;draft=saved;
            for(int i=0;i<5;i++)boxes[i]->setCurrentIndex(boxes[i]->findData(saved.keys[i]));
            sliders[0]->setValue(saved.width);sliders[1]->setValue(saved.face);sliders[2]->setValue(saved.size);
            loading=false;refresh();
            editor.show();
        }
        editor.showNormal();editor.raise();editor.activateWindow();
    };
    menu.addAction("Изменить",openEditor);
    menu.addAction("Выход",&app,&QApplication::quit);
    QObject::connect(&tray,&QSystemTrayIcon::activated,[&](auto reason){
        if(reason==QSystemTrayIcon::Trigger||reason==QSystemTrayIcon::DoubleClick)openEditor();
    });
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&editor,&QDialog::reject);
    QObject::connect(&editor,&QDialog::rejected,[&](){if(!active)app.quit();});
    auto restore=[&](){
        Look look;
        look.keys=settings.value("choices").toStringList();
        if(look.keys.size()!=boxes.size())return false;
        for(int i=0;i<boxes.size();++i)
            if(boxes[i]->findData(look.keys[i])<0)return false;
        look.color=QColor(settings.value("color").toString());
        if(!look.color.isValid())return false;
        look.width=settings.value("width").toInt();
        look.face=settings.value("faceSize").toInt();
        look.size=settings.value("size").toInt();
        const int values[]={look.width,look.face,look.size};
        for(int i=0;i<3;++i)
            if(values[i]<sliders[i]->minimum()||values[i]>sliders[i]->maximum())return false;
        draft=look;
        return true;
    };
    auto showPet=[&](){
        if(!active){
            pet.pos=editor.screen()->availableGeometry().center();
            pet.idleSince=pet.age.elapsed();
            const auto pin=settings.value("pinnedPosition");
            if(pin.canConvert<QPoint>()){
                pet.pinned=true;
                if(QGuiApplication::screenAt(pin.toPoint()))pet.pos=pin.toPoint();
            }
        }
        active=true;saved=draft;
        editor.hide();
        quit->show();
        save->setText("Применить");
        pet.lastInput={};
        pet.apply(saved);
        pet.setFixedSize(saved.size*2,saved.size*2);
        pet.place();pet.show();pet.raise();
        tray.setIcon(QIcon(pet.grab()));tray.show();
    };
    QObject::connect(&buttons,&QDialogButtonBox::accepted,[&](){
        settings.setValue("choices",draft.keys);
        settings.setValue("color",draft.color.name());
        settings.setValue("width",draft.width);
        settings.setValue("faceSize",draft.face);
        settings.setValue("size",draft.size);
        settings.sync();
        if(settings.status()!=QSettings::NoError)
            QMessageBox::warning(&editor,"Vibe Pets","Не удалось сохранить питомца в "+settings.fileName());
        showPet();
    });
    QTimer timer;
    QObject::connect(&timer,&QTimer::timeout,[&](){
        if(editor.isVisible())preview.update();
        if(active)pet.tick();
    });
    timer.start(16);
    if(restore())showPet();
    else openEditor();
    if(verify){
        if(pet.pinned!=settings.contains("pinnedPosition") ||
           (pet.pinned && pet.pos.toPoint()!=settings.value("pinnedPosition").toPoint()))return 36;
        return active && !editor.isVisible() && pet.isVisible() && tray.isVisible()
            && saved.keys[0]=="bear" && saved.color.name()=="#123456"
            && saved.width==92 && saved.face==87 && saved.size==130 ? 0 : 14;
    }
    if(testing){
        if(!editor.isVisible())return 15;
        boxes[0]->setCurrentIndex(boxes[0]->findData("bear"));
        draft.color="#123456";
        sliders[0]->setValue(92);sliders[1]->setValue(87);sliders[2]->setValue(130);
        save->click();
        app.processEvents();
        for(int rotation=0;rotation<360;rotation+=10){
            pet.angle=rotation;
            pet.impact=.19;
            pet.side=rotation%20==0;
            pet.repaint();
            auto frame=pet.grab().toImage();
            if(!pet.mask().isEmpty() || !frame.hasAlphaChannel())return 17;
            for(int i=0;i<frame.width();++i){
                int end=frame.width()-1;
                if(qAlpha(frame.pixel(i,0)) || qAlpha(frame.pixel(i,end)) ||
                   qAlpha(frame.pixel(0,i)) || qAlpha(frame.pixel(end,i)))return 18;
            }
        }
        if(app.platformName()=="xcb" && pet.lastInput.isEmpty())return 19;
        pet.angle=pet.impact=0;
        if(app.screens().size()>=2){
            auto from=pet.pos;
            auto to=QPointF(app.screens()[1]->availableGeometry().center());
            if(app.screens()[1]->geometry().contains(from.toPoint()))to=app.screens()[0]->availableGeometry().center();
            auto send=[&](QEvent::Type type,QPointF point){
                QMouseEvent e(type,point-QPointF(pet.QWidget::pos()),point,
                    type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                    type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
                QApplication::sendEvent(&pet,&e);
                app.processEvents();
            };
            send(QEvent::MouseButtonPress,from);
            QThread::msleep(16);
            send(QEvent::MouseMove,to);
            send(QEvent::MouseButtonRelease,to);
            if(pet.held||pet.pos!=to||pet.velocity.isNull()||
               QLineF(pet.mapToGlobal(QPoint(pet.width()/2,pet.height()/2)),to).length()>2)return 9;
            qInfo()<<"Drag"<<from<<to<<"tray available"<<tray.isSystemTrayAvailable();
        }
        QMouseEvent rightPress(QEvent::MouseButtonPress,QPointF(),pet.pos,Qt::RightButton,Qt::RightButton,Qt::NoModifier);
        QMouseEvent rightRelease(QEvent::MouseButtonRelease,QPointF(),pet.pos,Qt::RightButton,Qt::NoButton,Qt::NoModifier);
        pet.mousePressEvent(&rightPress);pet.mouseReleaseEvent(&rightRelease);
        if(editor.isVisible() || pet.held || pet.pinned)return 31;
        auto mouse=[&](QEvent::Type type,QPointF point,Qt::MouseButton button,Qt::MouseButtons down){
            QMouseEvent event(type,QPointF(),point,button,down,Qt::NoModifier);
            QApplication::sendEvent(&pet,&event);
        };
        const auto left=Qt::LeftButton,right=Qt::RightButton;
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        mouse(QEvent::MouseButtonPress,pet.pos,right,left|right);
        mouse(QEvent::MouseButtonRelease,pet.pos,right,left);
        mouse(QEvent::MouseButtonRelease,pet.pos,left,Qt::NoButton);
        if(!pet.pinned || pet.held || !pet.mood.isEmpty())return 32;
        auto destination=pet.pos+QPointF(45,-55);
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        mouse(QEvent::MouseMove,destination,Qt::NoButton,left);
        mouse(QEvent::MouseButtonRelease,destination,left,Qt::NoButton);
        QThread::msleep(16);pet.tick();
        if(pet.pos!=destination || !pet.velocity.isNull() ||
           settings.value("pinnedPosition").toPoint()!=destination.toPoint())return 33;
        if(QProcess::execute(app.applicationFilePath(),{"--test-restore",folder})!=0)return 34;
        mouse(QEvent::MouseButtonPress,pet.pos,right,right);
        mouse(QEvent::MouseButtonRelease,pet.pos,right,Qt::NoButton);
        QThread::msleep(16);pet.tick();
        if(pet.pinned || pet.pos.y()<=destination.y() || settings.contains("pinnedPosition"))return 35;
        openEditor();boxes[0]->setCurrentIndex(0);editor.reject();openEditor();
        if(!active||!tray.isVisible()||draft.keys!=saved.keys||!pet.isVisible())return 2;
        if(QProcess::execute(app.applicationFilePath(),{"--test-restore",folder})!=0)return 16;
        for(auto shape:lists[0].toArray())for(auto material:lists[2].toArray()){
            draft.keys[0]=shape[0].toString();draft.keys[2]=material[0].toString();
            if(QImage(":/"+draft.keys[0]+"-"+draft.keys[2]+".webp").isNull())return 3;
            preview.apply(draft);
            if(preview.body.toImage().pixelColor(256,110).alpha()==0&&draft.keys[0]!="arch")return 4;
        }
        for(auto face:lists[1].toArray()){
            preview.look.keys[1]=face[0].toString();
            if(preview.grab().isNull())return 5;
        }
        QList<QRect> screens={{-800,0,800,600},{0,0,800,600}};
        Motion m;
        m.pos={-22,300};m.velocity={800,0};
        for(int i=0;i<20;i++)m.step(.005,{40,40},screens);
        if(m.pos.x()<40)return 6;
        m.pos={759,559};m.velocity={500,500};
        if(m.step(.005,{40,40},screens)!=3||m.velocity.x()>=0||m.velocity.y()>=0)return 7;
        for(int i=0;i<1500;i++)m.step(.005,{40,40},screens);
        if(m.pos.y()!=559||abs(m.velocity.x())>.1)return 8;
        const QList<QRect> offset={{-800,0,800,600},{0,150,800,450}};
        auto drag=[&](int x,int y){
            return Motion::constrainDrag({double(x),double(y)},{double(x),double(y)},
                                         QRectF(-40,-35,80,70),offset);
        };
        if(drag(-800,0)!=QPointF(-760,35)||drag(799,150)!=QPointF(760,185)||
           drag(-1,80)!=QPointF(-40,80)||drag(-1,300)!=QPointF(-1,300)||
           drag(0,300)!=QPointF(0,300)||drag(799,599)!=QPointF(760,599))return 23;
        Motion spring;
        spring.pos={400,300};
        spring.launch({10,0},40,screens);
        double weak=spring.velocity.x();
        spring.launch({40,25},40,screens);
        if(weak<=0 || spring.velocity.x()<=weak || spring.velocity.y()<=0)return 25;
        spring.launch({-40,0},40,screens);
        if(spring.velocity.x()>=-weak)return 26;
        for(double depth:{5.,40.,100.,200.}){
            Motion jump;
            jump.pos={400,559+depth};
            jump.launch({},40,screens);
            if(!jump.risingFromBelow || jump.pos.y()!=559+depth)return 27;
            double peak=jump.pos.y();
            for(int i=0;i<400;++i){
                double before=jump.pos.y();
                jump.step(.005,{40,40},screens);
                if(std::abs(jump.pos.y()-before)>5)return 28;
                peak=qMin(peak,jump.pos.y());
            }
            if(peak<546 || peak>550 || jump.pos.y()!=559)return 29;
        }
        Motion passage;
        passage.pos={300,590};
        passage.launch({},40,{{0,0,800,600},{0,600,800,600}});
        if(passage.risingFromBelow)return 30;
        pet.idleSince=1000;
        if(pet.asleep(80999)||!pet.asleep(81000)||!pet.asleep(90000)||
           pet.pose(81000)==pet.pose(82900))return 24;
        QMouseEvent hover(QEvent::MouseMove,QPointF(),pet.pos,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
        pet.mouseMoveEvent(&hover);
        if(pet.expression(67999)!=saved.keys[1] || pet.expression(68000)!="sleepy" ||
           pet.expression(77999)!="sleepy" || pet.expression(78000)!="closed")return 10;
        QMouseEvent press(QEvent::MouseButtonPress,QPointF(),pet.pos,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        pet.mousePressEvent(&press);
        if(pet.asleep(91000)||pet.expression(78001)!=saved.keys[1])return 11;
        pet.last=pet.pos;pet.grip={};pet.velocity={1000,0};pet.sample.start();
        QThread::msleep(10);
        QMouseEvent shake(QEvent::MouseMove,QPointF(),pet.pos-QPointF(100,0),
                          Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        pet.mouseMoveEvent(&shake);
        if(pet.expression(78002)!="focus")return 12;
        QMouseEvent release(QEvent::MouseButtonRelease,QPointF(),pet.pos,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        pet.mouseReleaseEvent(&release);
        auto released=pet.idleSince;
        if(released<0 || pet.held)return 20;
        pet.velocity={1000,300};pet.spin=300;
        pet.tick();
        if(pet.idleSince!=released)return 21;
        pet.mousePressEvent(&press);
        pet.mouseReleaseEvent(&release);
        if(pet.idleSince<0 || pet.mood.isEmpty())return 22;
        qInfo()<<"OK"<<app.platformName()<<app.screens().size();
        return 0;
    }
    return app.exec();
}
