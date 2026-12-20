#include <QtWidgets>
#include <cmath>
#ifdef Q_OS_LINUX
#if QT_CONFIG(xcb)
#include <xcb/xcb.h>
#endif
#endif

static bool useRussian(const QString &tag){
    static const QSet<QString> slavic={
        "be","ru","uk","rue", // East Slavic
        "cs","pl","sk","csb","dsb","hsb","szl", // West Slavic
        "bg","bs","hr","mk","sl","sr","cnr","sh" // South Slavic
    };
    return slavic.contains(tag.section(QRegularExpression("[-_.@]"),0,0).toLower());
}

static bool russianUi(){
    static const bool russian=[]{
#ifdef Q_OS_LINUX
        // Qt may prefer LANGUAGE even when the launcher explicitly sets LC_ALL.
        const auto overrideLocale=qEnvironmentVariable("LC_ALL");
        if(!overrideLocale.isEmpty())return useRussian(overrideLocale);
#endif
        const auto system=QLocale::system();
        const auto languages=system.uiLanguages();
        return useRussian(languages.isEmpty()?system.name():languages.first());
    }();
    return russian;
}

static QString uiText(const QString &english){
    static const QJsonObject translations=[]{
        QFile file(":/ru.json");
        if(russianUi() && file.open(QIODevice::ReadOnly))
            return QJsonDocument::fromJson(file.readAll()).object();
        return QJsonObject{};
    }();
    return translations.value(english).toString(english);
}

QJsonObject dataSet;
QHash<QString,QPainterPath> paths;

// All imported paths consist of a move and a sequence of cubic curves.
QPainterPath curve(QString s) {
    if (auto it=paths.constFind(s); it!=paths.cend()) return it.value();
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
    QPainterPath silhouette;
    QPolygonF contour;
    QPointF gaze;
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
    int previewWidth=205;
    bool side=false;
    Portrait(){
        age.start();
        setFixedSize(244,244);
    }
    void apply(const Look &next){
        if(!body.isNull() && look.keys[0]==next.keys[0] && look.keys[2]==next.keys[2]
           && look.color==next.color){
            look=next;
            mood.clear();
            update();
            return;
        }
        previous=body;
        change.start();
        look=next;
        mood.clear();
        QString shape=look.keys[0],finish=look.keys[2];
        silhouette=curve(dataSet["outlines"][shape].toString());
        contour=silhouette.toFillPolygon();
        body=QPixmap(512,480);
        body.fill(Qt::transparent);
        QPainter p(&body);
        p.fillRect(body.rect(),look.color);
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
            m.fillPath(silhouette,Qt::white);
        }
        m.end();
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.drawPixmap(0,0,mask);
        update();
    }
    int reactionDuration() const {return mood=="dance"?1800:1450;}
    bool reacting() const {
        return !mood.isEmpty() && action.isValid() && action.elapsed()<reactionDuration();
    }
    void react(){
        mood=look.keys[4];
        if(mood=="random"){
            auto list=dataSet["lists"][4].toArray();
            mood=list[QRandomGenerator::global()->bounded(1,int(list.size()))][0].toString();
        }
        action.restart();
    }
    void mousePressEvent(QMouseEvent*) override {if(!reacting())react();}
    // Only restrict mouse input. Reshaping the visible window during a
    // repaint exposes unpainted strips while the compositor moves it.
    QRegion lastInput;
    QTransform inputTransform;
    qreal inputScale=0;
    bool inputDecoration=false;
    qint64 inputTime=-1;
    bool refreshInput(const QTransform &tr,bool decoration,qint64 now){
        const auto scale=devicePixelRatioF();
        if(!lastInput.isEmpty() && inputScale==scale && inputDecoration==decoration){
            // Window movement does not change the local hit area. Keep subpixel
            // changes inside the five-pixel padding and coalesce fast rotations.
            if(tr==inputTransform)return false;
            if(now-inputTime<30)return false;
            bool changed=false;
            for(QPointF corner:{QPointF(0,0),QPointF(320,0),QPointF(0,300),QPointF(320,300)}){
                const QPointF delta=tr.map(corner)-inputTransform.map(corner);
                if(QPointF::dotProduct(delta,delta)>1){changed=true;break;}
            }
            if(!changed)return false;
        }
        inputTransform=tr;
        inputDecoration=decoration;
        inputScale=scale;
        inputTime=now;
        return true;
    }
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
        rects.reserve(region.rectCount());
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
        double k=isWindow()?look.size/320.:previewWidth/320.;
        tr.scale(k,k);
        double t=now*.001;
        double u=action.isValid()?double(action.elapsed())/reactionDuration():1;
        if(u>=1) mood.clear();
        if(asleep(now))u=std::fmod((now-idleSince-80000)/3800.,1.);
        const QString &state=asleep(now)?sleepState:mood;
        double x=0,y=0,r=angle+3*gaze.x(),s=1,b=impact*(side?-1:1);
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
        const double fade=qMin(1.,change.elapsed()/340.);
        p.setWorldTransform(pose(now),true);
        const QString &state=asleep(now)?sleepState:mood;
        if(isWindow() && qApp->platformName()=="xcb"){
            // Keep transparent margins from stealing clicks on the desktop.
            QTransform tr=p.worldTransform();
            tr.scale(look.width*.01,1);
            tr.translate(-160,-150);
            if(refreshInput(tr,!state.isEmpty(),now)){
                rebuildInput(tr,p.worldTransform(),!state.isEmpty());
            }
        }
        drawPortrait(p,now,fade);
    }
    void rebuildInput(const QTransform &tr,const QTransform &world,bool decoration){
        auto outline=tr.map(silhouette);
        QPainterPathStroker stroke;
        stroke.setWidth(10);
        QRegion region(outline.toFillPolygon().toPolygon());
        region+=QRegion(stroke.createStroke(outline).toFillPolygon().toPolygon());
        if(decoration) region+=QRegion(world.mapRect(QRectF(83,-170,116,100)).toRect());
        QTransform pixels=QTransform::fromScale(devicePixelRatioF(),devicePixelRatioF());
        updateInput(pixels.map(region));
    }

    void drawPortrait(QPainter &p,qint64 now,double fade){
        const double t=now*.001;
        const QString &state=asleep(now)?sleepState:mood;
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
        const double wander=idle?8*pow(sin(.483*t),5):0;
        p.translate(wander*(1-gaze.manhattanLength()*.65)+14*gaze.x()*look.width*.01,
                    place["offset"].toDouble()+10*gaze.y());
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

// Render a neutral pose directly, without animation, rotation or window margins.
static QPixmap portraitIcon(Look look, int extent, double coverage){
    look.keys[3]="still";
    Portrait portrait;
    portrait.apply(look);
    QPixmap image(extent,extent);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
    painter.translate(extent/2.,extent/2.);
    double scale=extent*coverage/320.;
    painter.scale(scale,scale);
    portrait.drawPortrait(painter,0,1);
    return image;
}

static QRect visibleBounds(const QImage &image){
    int left=image.width(),top=image.height(),right=-1,bottom=-1;
    for(int y=0;y<image.height();++y){
        const auto row=reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for(int x=0;x<image.width();++x){
            if(qAlpha(row[x])<8)continue;
            left=qMin(left,x);right=qMax(right,x);
            top=qMin(top,y);bottom=y;
        }
    }
    return QRect(QPoint(left,top),QPoint(right,bottom));
}

static QIcon trayIcon(const Look &look){
    // Leave room for the widest shape before fitting the actual silhouette.
    auto source=portraitIcon(look,512,.8);
    auto bounds=visibleBounds(source.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied));
    if(bounds.isEmpty())return QIcon(source);
    int span=qMax(bounds.width(),bounds.height());
    int side=span+2*qRound(span*.03);
    QPixmap tile(side,side);
    tile.fill(Qt::transparent);
    QPainter painter(&tile);
    painter.drawPixmap(tile.rect().center()-bounds.center(),source);
    painter.end();
    return QIcon(tile);
}

#include "editor.h"

struct Motion {
    QPointF pos,velocity;
    double spin=0;
    static QRect arena(QPointF center,const QList<QRect>& screens){
        if(screens.size()==1)return screens.first();
        double best=1e30;
        QRect result;
        for(auto a:screens){
            QPointF near(qBound(double(a.left()),center.x(),double(a.right())),
                         qBound(double(a.top()),center.y(),double(a.bottom())));
            auto delta=near-center;
            auto d=QPointF::dotProduct(delta,delta);
            if(d==0)return a;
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
        auto kick=[](double distance){return qBound(-1900.,distance*14.,1900.);};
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
        pos+=velocity*dt;
        pos.ry()+=.5*gravity*dt*dt;
        velocity.ry()+=gravity*dt;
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
        auto bounds=tr.map(silhouette).boundingRect();
        const QPointF target=pointer-grip;
        pos=constrainDrag(target,pointer,bounds,screens);
        // Animation and tilt also move the outline. Only pointer travel charges the spring.
        if(moved)compression=pos-target;
        place();
    }
    QElapsedTimer sample,clock;
    qint64 remainderNs=0;
    static QPointF filteredVelocity(QPointF prior,QPointF speed,double dt){
        // Match the old response at 16 ms, independent of the mouse polling rate.
        auto result=speed+(prior-speed)*std::exp(-50*dt);
        double squared=QPointF::dotProduct(result,result);
        if(squared>3000.*3000)result*=3000./std::sqrt(squared);
        return result;
    }
    // Signed deformation with a critically damped return. A collision changes
    // the rate, never the displayed shape. Peak compression takes about 55 ms.
    double impactDrive=0;
    void relaxImpact(double dt){
        const double decay=std::exp(-18*dt);
        double deformation=((side?-impact:impact)+impactDrive*dt)*decay;
        impactDrive*=decay;
        side=deformation<0;
        impact=std::abs(deformation);
        if(impact<.00001 && std::abs(impactDrive)<.0001)impact=impactDrive=0;
    }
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
    bool ignoreReactionClick=false;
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
        // A press during a reaction stays ignored even if released after it ends.
        ignoreReactionClick=reacting();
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
        double dt=sample.nsecsElapsed()*1e-9;
        if(dt>=.006){
            auto speed=(point-last)/dt;
            if(QPointF::dotProduct(speed,velocity)<-240000){
                impactDrive=-4.5;
                mood="working";action.restart();
            }
            velocity=filteredVelocity(velocity,speed,dt);
            last=point;sample.restart();
        }
        dragToPointer(moved);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->buttons()==Qt::NoButton)idleSince=age.elapsed();
        if(!held||e->button()!=Qt::LeftButton)return;
        if(pointer!=e->globalPosition())mouseMoveEvent(e);
        held=false;setCursor(Qt::OpenHandCursor);
        const bool trigger=!dragged && !pinGesture && !ignoreReactionClick && !reacting();
        if(pinned){
            velocity={};spin=0;
            savePin();
            if(trigger)react();
            return;
        }
        if(sample.elapsed()>85||!dragged)velocity={};
        // Keep gentle throws responsive and soften the fastest flicks.
        const double speed=std::hypot(velocity.x(),velocity.y());
        if(speed>0)velocity*=2100*std::tanh(speed/2100)/speed;
        QList<QRect> screens;
        for(auto screen:qApp->screens())screens<<screen->availableGeometry();
        clock.restart();
        remainderNs=0;
        launch(dragged?compression:QPointF(),look.size*150./320,screens);
        spin=velocity.x()*.46;
        if(trigger)react();
    }
    void advance(qint64 ns,QPointF half,const QList<QRect>& screens){
        // Integer accumulation keeps collision timings identical across frame rates.
        constexpr qint64 stepNs=2000000;
        constexpr double dt=stepNs*1e-9;
        remainderNs+=ns;
        // Recheck the work area even at rest: a resize or a moved panel can
        // remove support. Multiple monitors can also have a passage below.
        if(screens.size()==1 && velocity.isNull() && spin==0 && angle==0 && impact==0 && impactDrive==0){
            const auto &area=screens.first();
            if(pos.y()==area.bottom()-half.y() && pos.x()>=area.left()+half.x() &&
               pos.x()<=area.right()-half.x()){
                remainderNs%=stepNs;
                return;
            }
        }
        while(remainderNs>=stepNs){
            remainderNs-=stepNs;
            relaxImpact(dt);
            const QPointF incoming=velocity;
            int hit=step(dt,half,screens);
            if(hit){
                const bool horizontal=hit==1 || (hit==3 && abs(incoming.x())>abs(incoming.y()));
                const double speed=abs(horizontal?incoming.x():incoming.y());
                impactDrive=(horizontal?-1:1)*qMin(7.,speed*.006);
            }
            angle=std::remainder(angle+spin*dt,360.);
            spin*=std::exp(-dt*.9);
            // Ease into alignment instead of snapping upright at low spin.
            const double alignment=qBound(0.,(170.-abs(spin))/100.,1.);
            angle-=qBound(-480.,angle*6.,480.)*alignment*dt;
            if(abs(spin)<.001)spin=0;
            if(abs(velocity.x())<.001)velocity.setX(0);
        }
    }
    QPointF gazeTarget;
    qint64 nextGazeSample=0;
    QPointF lookToward(QPointF cursor,qint64 now){
        constexpr double reach=77.;
        const QPointF offset=cursor-pos;
        if(offset.manhattanLength()>2*(look.size+reach))return {};
        auto tr=pose(now);
        tr.scale(look.width*.01,1);
        tr.translate(-160,-150);
        const auto local=tr.inverted().map(offset);
        double distance=0;
        if(!silhouette.contains(local)){
            // Measure in screen pixels so narrow and concave shapes react at the edge.
            double best=reach*reach;
            for(int i=1;i<contour.size();++i){
                const auto a=tr.map(contour.at(i-1));
                const auto edge=tr.map(contour.at(i))-a;
                const double length2=QPointF::dotProduct(edge,edge);
                if(!length2)continue;
                const double t=qBound(0.,QPointF::dotProduct(offset-a,edge)/length2,1.);
                const auto delta=offset-a-edge*t;
                best=qMin(best,QPointF::dotProduct(delta,delta));
            }
            if(best>=reach*reach)return {};
            distance=std::sqrt(best);
        }
        const double strength=1-distance/reach;
        const auto direction=local-QPointF(160,150);
        return direction*(strength*strength*(3-2*strength)/qMax(115.,std::hypot(direction.x(),direction.y())));
    }
    // XWayland can keep reporting the last pointer position after a leave.
    QPoint exitCursor;
    bool awaitingPointer=false;
    void leaveEvent(QEvent *event) override {
        QWidget::leaveEvent(event);
        if(qApp->platformName()=="xcb" && qEnvironmentVariableIsSet("WAYLAND_DISPLAY")){
            exitCursor=QCursor::pos();
            awaitingPointer=true;
            gazeTarget={};
        }
        nextGazeSample=0;
    }
    void enterEvent(QEnterEvent *event) override {
        QWidget::enterEvent(event);
        awaitingPointer=false;
        nextGazeSample=0;
    }
    void sampleCursor(QPoint cursor,qint64 now){
        if(awaitingPointer && cursor==exitCursor){
            gazeTarget={};
            return;
        }
        awaitingPointer=false;
        gazeTarget=lookToward(cursor,now);
    }
    bool followCursor(qint64 now,double elapsed){
        if(held || !mood.isEmpty() || asleep(now) || abs(spin)>1 ||
           velocity.manhattanLength()>5 || impact>.01){
            gazeTarget={};
        } else if(now>=nextGazeSample){
            sampleCursor(QCursor::pos(),now);
            nextGazeSample=now+45;
        }
        auto previous=gaze;
        const double rate=gazeTarget.isNull()?18.:13.;
        gaze+=(gazeTarget-gaze)*(1-std::exp(-elapsed*rate));
        if((gazeTarget-gaze).manhattanLength()<.002)gaze=gazeTarget;
        return previous!=gaze;
    }
    QString staticFace;
    void tick(){
        const qint64 ns=qMin<qint64>(50000000,clock.nsecsElapsed());
        clock.restart();
        const double elapsed=ns*1e-9;
        if(held || pinned){
            remainderNs=0;
            relaxImpact(elapsed);
            if(held){
                if(sample.elapsed()>85)velocity={};
                double target=qBound(-38.,velocity.x()*.022,38.);
                angle=target+(angle-target)*std::exp(-elapsed*11);
                if(dragged)dragToPointer();
            } else angle*=std::exp(-elapsed*12);
        } else {
            QList<QRect> screens;
            for(auto screen:qApp->screens()) screens<<screen->availableGeometry();
            if(screens.empty())return;
            QPointF half(look.size*look.width/200.,look.size*150./320);
            advance(ns,half,screens);
            place();
        }
        if(abs(angle)<.001)angle=0;
        // A still pose can change expression before its sleep animation starts.
        const auto now=age.elapsed();
        const bool turning=followCursor(now,elapsed);
        if(!turning && look.keys[3]=="still" && mood.isEmpty() && !asleep(now) &&
           !angle && !impact && change.elapsed()>=340){
            const auto face=expression(now);
            if(staticFace==face)return;
            staticFace=face;
        } else staticFace.clear();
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
    app.setApplicationVersion(QStringLiteral(VIBEPETS_VERSION));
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
        QMessageBox::critical(nullptr,"Vibe Pets",uiText("Install the Qt 6 WebP plugin."));
        return 1;
    }
    Look logo;
    logo.keys={"square","pixel","satin","still","random"};
    logo.color=Qt::black;
    app.setWindowIcon(QIcon(portraitIcon(logo,512,1.)));
    PetEditor editor(settings);
    auto save=editor.save;
    auto &draft=editor.draft;
    auto &preview=editor.preview;
    auto &sliders=editor.sliders;
    Look saved;
    Pet pet(settings);
    bool active=false;
    QMenu menu;
    QSystemTrayIcon tray;
    tray.setContextMenu(&menu);
    tray.setToolTip("Vibe Pets");
    auto openEditor=[&](){
        if(!editor.isVisible()){
            editor.resetDraft(saved,settings.value("name").toString());
            editor.show();
        }
        editor.showNormal();editor.raise();editor.activateWindow();
    };
    menu.addAction(uiText("Edit"),openEditor);
    menu.addAction(uiText("Exit"),&app,&QApplication::quit);
    QObject::connect(&tray,&QSystemTrayIcon::activated,[&](auto reason){
        if(reason==QSystemTrayIcon::Trigger||reason==QSystemTrayIcon::DoubleClick)openEditor();
    });

    QObject::connect(&editor,&QDialog::rejected,[&](){if(!active)app.quit();});
    auto restore=[&](){
        Look look;
        const auto defaults=look.keys;
        look.keys=settings.value("choices").toStringList();
        if(look.keys.size()!=5)return false;
        // Preserve other choices in saves that used the retired shape or eyes.
        if(look.keys[0]=="arch")look.keys[0]=defaults[0];
        if(look.keys[1]=="zipply")look.keys[1]=defaults[1];
        for(int i=0;i<5;++i)
            if(!editor.supports(i,look.keys[i]))return false;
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

        pet.staticFace.clear();
        pet.lastInput={};
        pet.apply(saved);
        pet.setFixedSize(saved.size*2,saved.size*2);
        pet.clock.restart();pet.remainderNs=0;
        pet.place();pet.show();pet.raise();
        tray.setIcon(trayIcon(saved));tray.show();
    };
    QObject::connect(save,&QPushButton::clicked,[&](){
        settings.setValue("name",editor.petName());
        settings.setValue("choices",draft.keys);
        settings.setValue("color",draft.color.name());
        settings.setValue("width",draft.width);
        settings.setValue("faceSize",draft.face);
        settings.setValue("size",draft.size);
        settings.sync();
        if(settings.status()!=QSettings::NoError)
            QMessageBox::warning(&editor,"Vibe Pets",uiText("Could not save your pet to %1").arg(settings.fileName()));
        showPet();
    });
    QTimer timer;
    QObject::connect(&timer,&QTimer::timeout,[&](){
        if(editor.isVisible())preview.update();
        if(active)pet.tick();
    });
    timer.setTimerType(Qt::PreciseTimer);
    timer.start(16);
    if(restore())showPet();
    else openEditor();
    if(app.arguments().contains("--editor"))openEditor();
    if(verify){
        if(pet.pinned!=settings.contains("pinnedPosition") ||
           (pet.pinned && pet.pos.toPoint()!=settings.value("pinnedPosition").toPoint()))return 36;
        return active && !editor.isVisible() && pet.isVisible() && tray.isVisible()
            && settings.value("name").toString()=="Пиксель"
            && settings.value("customColor").toString()=="#123456"
            && saved.keys[0]=="bear" && saved.color.name()=="#123456"
            && saved.width==92 && saved.face==87 && saved.size==130 ? 0 : 14;
    }
    if(testing){
        if(!editor.isVisible())return 15;
        if(editor.windowIcon().isNull())return 50;
        auto logoImage=editor.windowIcon().pixmap(QSize(128,128),1.).toImage();
        if(logoImage.pixelColor(0,0).alpha()!=0 || logoImage.pixelColor(64,64).lightness()>80 ||
           logoImage.pixelColor(42,62).lightness()<200)return 51;
        auto click=[&](QString name){
            auto button=editor.findChild<QPushButton*>(name);
            if(!button)qFatal("Missing editor button: %s",qPrintable(name));
            button->click();
        };
        app.processEvents();
        if(editor.minimumSize()!=editor.maximumSize() ||
           (editor.windowFlags()&Qt::WindowMaximizeButtonHint))return 43;
        const QSize fixed=editor.size();
        auto nameField=editor.findChild<QLineEdit*>("petName");
        auto petLabel=editor.findChild<QLabel*>("petLabel");
        if(editor.petName()!="Vibe" || !petLabel || petLabel->text()!=uiText("Pet"))return 67;
        auto closeButton=editor.findChild<QPushButton*>("closeEditor");
        click("rename");
        click("rename");
        app.processEvents();
        if(nameField->isVisible() || closeButton->hasFocus())return 73;
        click("rename");
        if(!nameField->isVisible() || nameField->selectedText()!="Vibe")return 68;
        nameField->insert("Черновик");
        if(!petLabel->isVisible() || (russianUi()
            ? petLabel->geometry().right()>=nameField->x()
            : petLabel->x()<=nameField->geometry().right()))return 72;
        QKeyEvent escapeName(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
        QApplication::sendEvent(nameField,&escapeName);
        if(!editor.isVisible() || editor.petName()!="Vibe" || closeButton->hasFocus())return 69;
        click("rename");
        nameField->insert("  Пиксель  ");
        QKeyEvent enterName(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
        QApplication::sendEvent(nameField,&enterName);
        if(editor.petName()!="Пиксель" || settings.contains("name") || !editor.isVisible())return 70;
        if(closeButton->hasFocus() || save->text()!=uiText("Save"))return 74;
        if(!sliders[2]->isVisible())return 56;
        sliders[2]->setValue(90);
        if(draft.size!=90 || preview.previewWidth!=90 || draft.width!=saved.width)return 58;
        click("undo");
        if(draft.size!=saved.size)return 59;
        auto enterNumber=[&](int index,int number,int key){
            auto slider=sliders[index];
            auto field=slider->parentWidget()->findChild<QLineEdit*>("sliderValue");
            int before=slider->value();
            field->setFocus(Qt::MouseFocusReason);
            QMouseEvent press(QEvent::MouseButtonPress,QPointF(40,16),QPointF(),
                              Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(field,&press);
            if(field->selectedText()!=QString::number(before))return false;
            field->insert(QString::number(number));
            if(slider->value()!=before)return false;
            if(key==0){
                QMouseEvent outside(QEvent::MouseButtonPress,QPointF(15,320),QPointF(),
                                    Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
                QApplication::sendEvent(&editor,&outside);
            }else{
                QKeyEvent confirm(QEvent::KeyPress,key,Qt::NoModifier);
                QApplication::sendEvent(field,&confirm);
            }
            int expected=key==Qt::Key_Escape?before:qBound(slider->minimum(),number,slider->maximum());
            return editor.isVisible() && slider->value()==expected && field->text().startsWith(QString::number(expected));
        };
        if(!enterNumber(0,84,Qt::Key_Return) || draft.width!=84)return 62;
        if(!enterNumber(0,110,Qt::Key_Escape) || draft.width!=84)return 63;
        click("undo");
        if(!enterNumber(2,175,0) || draft.size!=175)return 66;
        click("undo");
        if(!enterNumber(2,250,Qt::Key_Enter) || draft.size!=216)return 64;
        click("undo");
        click("tab-2");
        if(!enterNumber(1,81,Qt::Key_Return) || draft.face!=81)return 65;
        click("undo");click("tab-0");
        auto bear=editor.findChild<QPushButton*>("choice-0-bear");
        if(bear->isVisible())return 44;
        click("expand-0");
        if(!bear->isVisible() || editor.size()!=fixed)return 45;
        click("expand-0");
        for(int tab=1;tab<5;++tab){
            click("tab-"+QString::number(tab));
            if(editor.size()!=fixed)return 46;
            if(editor.findChild<QPushButton*>("tab-"+QString::number(tab))->focusPolicy()&Qt::ClickFocus)return 49;
            if(tab==1){
                QTimer::singleShot(0,&editor,&QDialog::reject);
                click("custom-color");
                if(!editor.isVisible() || draft.color!=saved.color)return 47;
            }
        }
        if(editor.windowType()!=Qt::Window || !(editor.windowFlags()&Qt::FramelessWindowHint))return 37;
        auto panel=editor.grab().toImage();
        if(panel.pixelColor(0,0).alpha()!=0 || panel.pixelColor(40,10).alpha()!=255)return 48;
        click("shuffle");
        if(draft.keys[0]==saved.keys[0] || draft.keys[1]==saved.keys[1])return 38;
        const Look beforeTheme=draft;
        for(bool light:{true,false}){
            editor.applyTheme(light);
            auto image=editor.grab().toImage();
            auto bg=image.pixelColor(image.width()/2,10);
            if((bg.lightness()>128)!=light || draft.keys!=beforeTheme.keys ||
               draft.color!=beforeTheme.color)return 53;
        }
        click("undo");
        if(draft.keys!=saved.keys)return 39;
        click("redo");
        if(draft.keys==saved.keys)return 40;
        click("choice-4-dance");
        if(preview.mood!="dance")return 41;
        click("choice-0-bear");
        auto hex=editor.findChild<QLineEdit*>("hex");
        click("tab-1");
        for(QString code:QStringList{"#0088ff","#123456"}){
            hex->setText(code);
            hex->textEdited(hex->text());
            if(draft.color.name()!=code)return 42;
            for(auto b:editor.findChildren<QPushButton*>())
                if(b->accessibleName()=="#0088ff")b->click();
            if(draft.color.name()!="#0088ff")return 71;
            bool opened=false;
            QTimer::singleShot(0,&editor,[&]{
                if(auto picker=editor.findChild<QDialog*>("picker")){
                    opened=true;
                    picker->reject();
                }
            });
            click("custom-color");
            if(opened || draft.color.name()!=code)return 72;
            click("custom-color");
            if(!opened || draft.color.name()!=code)return 73;
        }
        sliders[0]->setValue(92);sliders[1]->setValue(87);sliders[2]->setValue(130);
        save->click();
        app.processEvents();
        if(tray.icon().isNull())return 52;
        auto fitsTray=[](const QIcon &icon){
            auto image=icon.pixmap(QSize(64,64),1.).toImage().convertToFormat(QImage::Format_ARGB32);
            auto bounds=visibleBounds(image);
            return qMax(bounds.width(),bounds.height())>=59 &&
                   image.rect().adjusted(1,1,-1,-1).contains(bounds);
        };
        if(!fitsTray(tray.icon()))return 54;
        for(QJsonValue shape:lists[0].toArray())for(int width:{75,115}){
            Look sample=saved;
            sample.keys[0]=shape[0].toString();
            sample.keys[2]=width==75?"knit":"satin";
            sample.width=width;
            if(!fitsTray(trayIcon(sample)))return 55;
        }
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
        openEditor();click("choice-0-cat");
        click("rename");nameField->insert("Другое имя");
        editor.reject();openEditor();
        if(editor.petName()!="Пиксель")return 71;
        if(!active||!tray.isVisible()||draft.keys!=saved.keys||!pet.isVisible())return 2;
        if(QProcess::execute(app.applicationFilePath(),{"--test-restore",folder})!=0)return 16;
        for(auto shape:lists[0].toArray())for(auto material:lists[2].toArray()){
            draft.keys[0]=shape[0].toString();draft.keys[2]=material[0].toString();
            if(QImage(":/"+draft.keys[0]+"-"+draft.keys[2]+".webp").isNull())return 3;
            preview.apply(draft);
            auto image=preview.body.toImage();
            if(image.pixelColor(256,240).alpha()==0 || image.pixelColor(0,0).alpha()!=0)return 4;
        }
        for(auto face:lists[1].toArray()){
            preview.look.keys[1]=face[0].toString();
            if(preview.grab().isNull())return 5;
        }
        QList<QRect> screens={{-800,0,800,600},{0,0,800,600}};
        // Same throw, including rebounds, at 125 and 40 frames per second.
        Pet fast(settings),slow(settings);
        for(auto petCase:{&fast,&slow}){
            petCase->pos={500,250};
            petCase->velocity={650,50};
            petCase->spin=300;
        }
        for(int i=0;i<125;i++)fast.advance(8000000,{40,40},screens);
        for(int i=0;i<40;i++)slow.advance(25000000,{40,40},screens);
        if(fast.pos!=slow.pos || fast.velocity!=slow.velocity || fast.angle!=slow.angle ||
           fast.impact!=slow.impact || fast.spin!=slow.spin)return 56;
        slow.impact=0;
        slow.impactDrive=-7;
        slow.relaxImpact(.016);
        if(!slow.side || slow.impact<=0 || slow.impact>.09)return 75;
        slow.relaxImpact(.040);
        if(slow.impact<.13 || slow.impact>.15)return 76;
        slow.relaxImpact(1.);
        if(slow.impact!=0 || slow.impactDrive!=0)return 77;
        fast.impactDrive=0;
        fast.pos={400,559};
        fast.velocity={};
        fast.spin=fast.angle=fast.impact=0;
        fast.advance(16000000,{40,40},{{0,0,800,600}});
        if(fast.pos.y()!=559 || !fast.velocity.isNull())return 59;
        fast.advance(16000000,{40,40},{{0,0,800,700}});
        if(fast.pos.y()<=559 || fast.velocity.y()<=0)return 60;
        QTransform input;
        if(!fast.refreshInput(input,false,0))return 71;
        fast.lastInput=QRegion(0,0,1,1);
        if(fast.refreshInput(input,false,40))return 72;
        input.scale(.81,1.19);
        if(fast.refreshInput(input,false,16) || !fast.refreshInput(input,false,32))return 73;
        if(!fast.refreshInput(input,true,33))return 74;
        Look still;
        still.keys[3]="still";
        fast.apply(still);
        QThread::msleep(350); // Let the 340 ms shape transition finish before measuring the edge.
        fast.silhouette=QPainterPath();
        fast.silhouette.addEllipse(QRectF(0,0,320,300));
        fast.contour=fast.silhouette.toFillPolygon();
        const auto center=fast.pos;
        if(fast.lookToward(center+QPointF(78,0),0).x()<.5 ||
           fast.lookToward(center-QPointF(78,0),0).x()>-.5 ||
           fast.lookToward(center-QPointF(0,72),0).y()>-.5 ||
           !fast.lookToward(center+QPointF(115,115),0).isNull())return 78;
        // The test ellipse has a horizontal radius of 72 px. Check 76 and 78 px beyond it.
        const QPoint nearby=center.toPoint()+QPoint(148,0);
        fast.sampleCursor(nearby,0);
        if(fast.gazeTarget.x()<=0)return 80;
        fast.gaze={1,0};
        fast.sampleCursor(center.toPoint()+QPoint(150,0),0);
        if(!fast.gazeTarget.isNull())return 81;
        fast.velocity={};
        fast.nextGazeSample=500;
        for(int i=0;i<25;i++)fast.followCursor(i*16,.016);
        if(!fast.gaze.isNull())return 82;
        fast.awaitingPointer=true;
        fast.exitCursor=nearby;
        fast.sampleCursor(nearby,0);
        if(!fast.gazeTarget.isNull())return 83;
        fast.sampleCursor(nearby-QPoint(1,0),0);
        if(fast.gazeTarget.x()<=0 || fast.awaitingPointer)return 84;
        fast.held=true;
        fast.gaze={1,0};
        if(!fast.followCursor(0,.016) || fast.gaze.x()<=0 || fast.gaze.x()>=1)return 79;
        Motion drop;
        drop.pos={400,100};
        for(int i=0;i<100;i++)drop.step(.005,{40,40},screens);
        if(abs(drop.pos.y()-337.5)>1e-7)return 57;
        QPointF speed(800,-400);
        auto first=Pet::filteredVelocity({},speed,.008);
        if(QLineF(Pet::filteredVelocity(first,speed,.008),
                  Pet::filteredVelocity({},speed,.016)).length()>1e-7)return 58;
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
        pet.look.keys[4]="dance";
        pet.mood.clear();
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        mouse(QEvent::MouseButtonRelease,pet.pos,left,Qt::NoButton);
        if(pet.mood!="dance")return 85;
        pet.look.keys[4]="joy";
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        mouse(QEvent::MouseButtonRelease,pet.pos,left,Qt::NoButton);
        if(pet.mood!="dance")return 86;
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        pet.mood.clear(); // Reaction ends while the button is down.
        mouse(QEvent::MouseButtonRelease,pet.pos,left,Qt::NoButton);
        if(!pet.mood.isEmpty())return 87;
        mouse(QEvent::MouseButtonPress,pet.pos,left,left);
        mouse(QEvent::MouseButtonRelease,pet.pos,left,Qt::NoButton);
        if(pet.mood!="joy")return 88;
        qInfo()<<"OK"<<app.platformName()<<app.screens().size();
        return 0;
    }
    return app.exec();
}
