#pragma once
#include <QSvgRenderer>

static QIcon glyph(QString name,QColor ink=Qt::white){
    QPixmap pix(72,72);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    if(name=="pencil"){
        p.scale(3,3);
        p.setPen(QPen(ink,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        QPainterPath pencil;
        pencil.moveTo(3.3,19.8);
        pencil.lineTo(4.2,15.9);
        pencil.quadTo(4.3,15.3,4.8,14.8);
        pencil.lineTo(15.7,3.9);
        pencil.cubicTo(18.3,1.3,22.7,5.7,20.1,8.3);
        pencil.lineTo(9.2,19.2);
        pencil.quadTo(8.7,19.7,8.1,19.8);
        pencil.lineTo(4.2,20.7);
        pencil.quadTo(3,21,3.3,19.8);
        pencil.closeSubpath();
        p.drawPath(pencil);
        p.drawLine(QPointF(13.8,5.8),QPointF(18.2,10.2));
    }else if(name=="dice" || name=="more" || name=="up"){
        p.scale(3,3);
        p.translate(12,12);
        p.setPen(QPen(ink,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        if(name=="up")p.drawPolyline(QPolygonF{{-6,3},{0,-3},{6,3}});
        else {
            if(name=="dice"){
                p.rotate(-12);
                p.drawRoundedRect(QRectF(-9,-9,18,18),5.3,5.3);
            }
            p.setBrush(ink);
            p.setPen(Qt::NoPen);
            for(int i=-1;i<=1;++i){
                if(name=="more")p.drawEllipse(QPointF(i*6,0),1.6,1.6);
                else for(int j:{-1,1})p.drawEllipse(QPointF(i*4,i*j*4),1.35,1.35);
            }
        }
    }else{
        QSvgRenderer svg(":/"+name+".svg");
        svg.render(&p);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(pix.rect(),ink);
    }
    return QIcon(pix);
}

class ColorPlane : public QWidget {
public:
    int hue=0,sat=0,val=0;
    std::function<void()> changed;
    QColor color()const{return QColor::fromHsv(hue,sat,val);}
    void load(QColor c){
        if(c.hsvHue()>=0)hue=c.hsvHue();
        sat=c.hsvSaturation();val=c.value();update();
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient h(0,0,width(),0),v(0,0,0,height());
        h.setColorAt(0,Qt::white);h.setColorAt(1,QColor::fromHsv(hue,255,255));
        v.setColorAt(0,Qt::transparent);v.setColorAt(1,Qt::black);
        p.setPen(Qt::NoPen);
        for(auto g:{h,v}){
            p.setBrush(g);
            p.drawRoundedRect(rect(),17,17);
        }
        p.setBrush(color());p.setPen(QPen(Qt::white,2));
        p.drawEllipse(QPointF(width()*sat/255.,height()*(255-val)/255.),7,7);
    }
    void adjust(int x,int y){
        sat=qBound(0,x,255);val=qBound(0,y,255);update();changed();
    }
    void mousePressEvent(QMouseEvent *e)override{
        adjust(qRound(e->position().x()*255/width()),255-qRound(e->position().y()*255/height()));
    }
    void mouseMoveEvent(QMouseEvent *e)override{mousePressEvent(e);}
    void keyPressEvent(QKeyEvent *e)override{
        int step=e->modifiers()&Qt::ShiftModifier?13:3;
        switch(e->key()){
        case Qt::Key_Left:adjust(sat-step,val);break;
        case Qt::Key_Right:adjust(sat+step,val);break;
        case Qt::Key_Up:adjust(sat,val+step);break;
        case Qt::Key_Down:adjust(sat,val-step);break;
        default:QWidget::keyPressEvent(e);
        }
    }
};

// Keep the slider as the single source of truth. Partial input does not
// change the portrait or create undo entries.
class SliderValue : public QLineEdit {
    QSlider *slider;
    QString unit;
    bool firstClick=false;

    void sync(){
        setText(QString::number(slider->value()));
    }
    void changeEvent(QEvent *event)override{
        QLineEdit::changeEvent(event);
        if(event->type()==QEvent::FontChange)
            setTextMargins(0,0,fontMetrics().horizontalAdvance(unit),0);
    }
    void paintEvent(QPaintEvent *event)override{
        QLineEdit::paintEvent(event);
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(rect(),Qt::AlignRight|Qt::AlignVCenter,unit);
    }
    void focusInEvent(QFocusEvent *event)override{
        QLineEdit::focusInEvent(event);
        firstClick=event->reason()==Qt::MouseFocusReason;
        sync();
        selectAll();
        // Toolbar buttons deliberately keep keyboard focus on mouse clicks.
        qApp->installEventFilter(this);
    }
    bool eventFilter(QObject *target,QEvent *event)override{
        if(event->type()==QEvent::MouseButtonPress && target!=this && hasFocus())
            clearFocus();
        return QLineEdit::eventFilter(target,event);
    }
    void mousePressEvent(QMouseEvent *event)override{
        if(firstClick && event->button()==Qt::LeftButton){
            firstClick=false;
            selectAll();
            event->accept();
            return;
        }
        firstClick=false;
        QLineEdit::mousePressEvent(event);
    }
    void focusOutEvent(QFocusEvent *event)override{
        qApp->removeEventFilter(this);
        if(!text().isEmpty())slider->setValue(text().toInt());
        QLineEdit::focusOutEvent(event);
        sync();
    }
    void keyPressEvent(QKeyEvent *event)override{
        switch(event->key()){
        case Qt::Key_Escape:
            sync();
            clearFocus();
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            clearFocus();
            break;
        default:
            QLineEdit::keyPressEvent(event);
        }
    }
public:
    SliderValue(QSlider *control,QString suffix):QLineEdit(control->parentWidget()),slider(control),unit(suffix){
        setObjectName("sliderValue");
        setFrame(false);
        setTextMargins(0,0,fontMetrics().horizontalAdvance(unit),0);
        setAccessibleName(slider->accessibleName());
        setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{1,3}"),this));
        setAccessibleDescription(QString("%1–%2%3").arg(slider->minimum()).arg(slider->maximum()).arg(unit));
        connect(slider,&QSlider::valueChanged,this,&SliderValue::sync);
        sync();
    }
};

class PetEditor : public QDialog {
    QSettings &settings;
    QColor customColor;
    bool customSelected=false;
    QMap<QString,QPushButton*> options[5], colors;
    QList<Look> history;
    int cursor=0,section=0;
    bool expanded=false;
    QPushButton *undo,*redo,*shuffle,*custom,*more[2]={};
    QLineEdit *hex=nullptr;
    QLabel *title,*petLabel;
    QLineEdit *nameField;
    QString nameDraft;
    QWidget *pages[5],*tabs,*footer,*indicator;
    QPropertyAnimation *slide;
    QSlider *menuSize;
    bool syncingSliders=false;
    bool light=false;
    QColor ink()const{return light?QColor("#19191c"):QColor("#fafafa");}
    QColor mutedIcon()const{return light?QColor("#75757e"):QColor("#96969b");}
    bool dragging=false;
    QPoint dragOffset;
    QDialog *openPicker=nullptr;
    QStringList keys[5];
    QMenu extras;
    QGraphicsOpacityEffect *opacity[2];

    QPushButton *button(QWidget *parent,QString text,QString role,QRect bounds){
        auto b=new QPushButton(text,parent);
        b->setProperty("role",role);
        b->setGeometry(bounds);
        b->setAutoDefault(false);
        b->setFocusPolicy(Qt::TabFocus);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    }

    QPushButton *circle(QWidget *parent,QString name,QString label,int x,int y){
        auto b=button(parent,"","circle",{x,y,40,40});
        b->setProperty("glyph",name);
        b->setIcon(glyph(name,ink()));b->setIconSize({23,23});
        b->setToolTip(label);b->setAccessibleName(label);
        return b;
    }

    void syncTheme(){
        bool useLight=qApp->palette().color(QPalette::Window).lightness()>=128;
#if QT_VERSION >= QT_VERSION_CHECK(6,5,0)
        auto scheme=qApp->styleHints()->colorScheme();
        if(scheme!=Qt::ColorScheme::Unknown)useLight=scheme==Qt::ColorScheme::Light;
#endif
        if(light!=useLight || styleSheet().isEmpty())applyTheme(useLight);
    }

public:
    void applyTheme(bool useLight){
        light=useLight;
        QString css=R"(
          QDialog#picker {background:#151516;border-radius:34px;}
          QLabel,QPushButton,QLineEdit {color:#fafafa;font-size:14px;}
          QLabel#title,QLabel#petLabel,QLineEdit#petName {font-size:21px;font-weight:550;}
          QLineEdit#petName {padding:0 10px;}
          QPushButton {border:0;background:transparent;padding:0;}
          QPushButton[role=circle] {background:#27272a;border-radius:20px;}
          QPushButton[role=circle]:hover {background:#39393d;}
          QPushButton#shuffle {background:#313131;}
          QPushButton#shuffle:hover {background:#404040;}
          QWidget#tabs {background:#090909;border-radius:22px;}
          QWidget#marker {background:#303033;border-radius:18px;}
          QPushButton[role=tab] {color:#aaa;font-weight:500;}
          QPushButton[role=tab]:checked {color:white;}
          QPushButton[role=choice]:checked {background:#303033;border-radius:26px;}
          QPushButton[role=more] {background:#1d1d1d;border-radius:26px;}
          QPushButton[role=material] {color:#c4c4c4;border-radius:22px;}
          QPushButton[role=material]:checked {color:white;background:#303033;}
          QPushButton[role=motion] {font-size:13px;color:#b8b8bf;background:#222225;border-radius:16px;}
          QPushButton[role=motion]:hover {background:#323236;color:white;}
          QPushButton[role=motion]:checked {background:rgba(0,136,255,41);color:#62baff;}
          QPushButton[role=primary] {background:#0088ff;color:white;font-size:15px;
              font-weight:500;border:1px solid rgba(255,255,255,56);border-radius:22px;}
          QPushButton[role=primary]:hover {background:#2098ff;}
          QPushButton[role=primary]:disabled {background:#31516e;}
          QPushButton:focus {outline:none;}
          QLabel[muted=true] {color:#c4c4c4;}
          QLineEdit {background:#29292c;color:white;border:none;border-radius:17px;font-size:15px;}
          QSlider::groove:horizontal {height:5px;background:#393939;border-radius:2px;}
          QSlider::sub-page:horizontal {background:#0088ff;border-radius:2px;}
          QSlider::handle:horizontal {background:white;width:20px;margin:-8px 0;border-radius:10px;}
        )";
        if(light)css+=R"(
          QDialog#picker {background:#ffffff;}
          QLabel,QPushButton {color:#19191c;}
          QPushButton[role=circle],QPushButton#shuffle {background:#ededf1;}
          QPushButton[role=circle]:hover,QPushButton#shuffle:hover {background:#dadbe1;}
          QWidget#tabs {background:#ebecf0;}
          QWidget#marker {background:white;}
          QPushButton[role=tab] {color:#595961;}
          QPushButton[role=tab]:checked {color:#161619;}
          QPushButton[role=choice]:checked,QPushButton[role=material]:checked {background:#e5e6ec;color:#17171b;}
          QPushButton[role=more] {background:#eff0f3;}
          QPushButton[role=material],QLabel[muted=true] {color:#505058;}
          QPushButton[role=motion] {color:#50505a;background:#eff0f4;}
          QPushButton[role=motion]:hover {background:#e3e4ea;color:#17171b;}
          QPushButton[role=motion]:checked {background:#dbeeff;color:#0063b9;}
          QPushButton[role=primary] {background:#0074da;color:white;}
          QPushButton[role=primary]:hover {background:#0064be;}
          QPushButton[role=primary]:disabled {background:#a7c6e3;}
          QLineEdit {background:#eff0f4;color:#19191c;}
          QSlider::groove:horizontal {background:#d8d9de;}
          QSlider::handle:horizontal {border:1px solid #c1c2c9;width:18px;}
        )";
        css+=R"(
          QLineEdit#sliderValue {background:transparent;font-size:14px;border:none;padding:0;}
        )";
        setStyleSheet(css);
        for(auto b:findChildren<QPushButton*>()){
            auto name=b->property("glyph").toString();
            if(!name.isEmpty())b->setIcon(glyph(name,ink()));
        }
        for(int g=0;g<2;++g)if(more[g])more[g]->setIcon(glyph("more",ink()));
        if(!history.isEmpty())refreshIcons(false);
        update();
    }
private:
    void paintEvent(QPaintEvent *)override{
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(light?"#ffffff":"#151516"));
        painter.drawRoundedRect(rect(),34,34);
    }

    void mousePressEvent(QMouseEvent *e)override{
        if(!openPicker && e->button()==Qt::LeftButton && e->position().y()<58){
            if(!windowHandle() || !windowHandle()->startSystemMove()){
                dragging=true;
                dragOffset=e->globalPosition().toPoint()-frameGeometry().topLeft();
            }
            e->accept();
            return;
        }
        QDialog::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(dragging && (e->buttons()&Qt::LeftButton)){
            move(e->globalPosition().toPoint()-dragOffset);
            return;
        }
        QDialog::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()==Qt::LeftButton)dragging=false;
        QDialog::mouseReleaseEvent(e);
    }
    void changeEvent(QEvent *e)override{
        if(e->type()==QEvent::WindowStateChange && (isMaximized() || isFullScreen()))
            showNormal();
        QDialog::changeEvent(e);
        if(e->type()==QEvent::ApplicationPaletteChange)syncTheme();
    }
    QIcon thumbnail(int group,QString key,bool selected){
        if(group==2){
            Portrait sample;
            Look look=draft;
            look.keys[0]="round";look.keys[2]=key;
            sample.apply(look);
            return QIcon(sample.body);
        }
        QPixmap image(144,144);
        image.fill(Qt::transparent);
        QPainter p(&image);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(72,72);
        if(group==0){
            p.scale(.45,.45);p.translate(-160,-150);
            p.fillPath(curve(dataSet["outlines"][key].toString()),selected?draft.color:mutedIcon());
        }else{
            if(group==4)key=dataSet["moodFaces"][key].toString("curious");
            QColor eyeInk=selected || key=="bright" || key=="curious"?ink():mutedIcon();
            if(group==4)eyeInk=selected?QColor(light?"#0063b9":"#62baff"):QColor(light?"#50505a":"#b8b8bf");
            p.scale(.637,.637);
            for(QJsonValue eye:dataSet["eyes"][key].toArray()){
                p.save();
                p.translate(eye["x"].toDouble()-160,eye["y"].toDouble()-140);
                p.scale(eye["flip"].toBool()?-1:1,1);
                p.fillPath(curve(eye["d"].toString()),eyeInk);
                p.restore();
            }
        }
        return QIcon(image);
    }

    void arrangeGallery(int g){
        auto visible=keys[g];
        if(!g && draft.keys[0]!="arch")visible.removeAll("arch");
        if(!expanded){
            visible=visible.mid(0,5);
            if(!visible.contains(draft.keys[g]))visible[4]=draft.keys[g];
        }
        for(auto b:options[g])b->hide();
        for(int i=0;i<visible.size();++i){
            auto b=options[g][visible[i]];
            int n=i<5?i:i+1;
            int offset=n>=12?(17-visible.size())*35:0;
            b->move(6+n%6*70+offset,n<6?8:68+(n/6-1)*57);
            b->show();
        }
        more[g]->setIcon(glyph(expanded?"up":"more",ink()));
        more[g]->setToolTip(expanded?uiText("Collapse"):g?uiText("More eyes"):uiText("More shapes"));
    }

    void arrange(){
        const int extra=expanded?110:0;
        int tools=section==4?303:122+extra+(section==0?42:0);
        int bar=height()-20-44-18-tools-12-44;
        int portrait=qMin(205,qRound((bar-58-28)*320./300));
        preview.previewWidth=qMax(84,portrait);
        if(section==0)preview.previewWidth=qRound(draft.size*qMin(1.,(bar-58-28)/202.5));
        preview.setGeometry(0,58,460,bar-58-8);
        shuffle->move(392,bar-62);
        tabs->move(23,bar);
        for(int i=0;i<5;++i){
            pages[i]->setGeometry(23,bar+56,414,tools);
            pages[i]->setVisible(i==section);
        }
        if(section==0 || section==2){
            int g=section/2;
            arrangeGallery(g);
            sliders[g]->parentWidget()->move(6,80+extra);
            if(section==0)sliders[2]->parentWidget()->move(6,122+extra);
        }
        preview.update();
    }

    void choices(int page,int group){
        auto parent=pages[page];
        auto buttons=new QButtonGroup(this);
        int i=0;
        for(QJsonValue item:dataSet["lists"][group].toArray()){
            QString key=item[0].toString(),title=uiText(item[1].toString());
            keys[group]<<key;
            auto b=button(parent,"",group<2?"choice":group==2?"material":"motion",{0,0,53,53});
            b->setObjectName(QString("choice-%1-%2").arg(group).arg(key));
            b->setCheckable(true);b->setToolTip(title);b->setAccessibleName(title);
            buttons->addButton(b);
            options[group][key]=b;
            if(group<2){
                int size=group?43:36;
                b->setIconSize({size,size});
            }else if(group==2){
                b->setGeometry(i%3*138+2,i/3*58+2,134,54);
                b->setText(title);
                b->setIconSize({38,36});
                QFont f=b->font();f.setLetterSpacing(QFont::AbsoluteSpacing,-.35);b->setFont(f);
            }else if(group==3){
                const int xs[]={0,101,176,257,330,419};
                b->setGeometry(xs[i],26,xs[i+1]-xs[i]-5,36);
                b->setText(title);
            }else if(i==0){
                b->setGeometry(298,76,116,36);
                b->setText("⤨  "+title);
            }else{
                b->setGeometry((i-1)%4*105,120+(i-1)/4*63,99,58);
                b->setText(title);
                b->setStyleSheet("QPushButton {padding-top:26px;}");
                auto icon=new QLabel(b);
                icon->setGeometry(32,1,34,34);
                icon->setAttribute(Qt::WA_TransparentForMouseEvents);
            }
            connect(b,&QPushButton::clicked,this,[this,group,key]{
                Look next=draft;
                next.keys[group]=key;
                edit(next);
                if(group==4)preview.react();
            });
            ++i;
        }
        if(group<2){
            more[group]=button(parent,"","more",{356,8,53,53});
            more[group]->setObjectName("expand-"+QString::number(group));
            more[group]->setIconSize({21,21});
            connect(more[group],&QPushButton::clicked,this,[this]{expanded=!expanded;arrange();});
        }
    }

    QSlider *scale(QWidget *parent,int i,QString label,int low,int high){
        auto row=new QWidget(parent);
        row->resize(402,36);
        auto name=new QLabel(label,row);
        name->setProperty("muted",true);
        int x=i==2?138:74;
        name->setGeometry(0,0,x-4,36);
        auto slider=new QSlider(Qt::Horizontal,row);
        slider->setGeometry(x,0,336-x,36);
        slider->setRange(low,high);
        slider->setAccessibleName(label);
        auto value=new SliderValue(slider,i==2?uiText(" px"):"%");
        value->setGeometry(338,2,64,32);
        connect(slider,&QSlider::valueChanged,this,[this,i,slider](int n){
            if(syncingSliders)return;
            Look next=draft;
            if(i==0)next.width=n;
            if(i==1)next.face=n;
            if(i==2)next.size=n;
            if(slider->isSliderDown())display(next);
            else edit(next);
        });
        connect(slider,&QSlider::sliderReleased,this,[this]{edit(draft);});
        return slider;
    }

    void picker(){
        QWidget shade(this);
        shade.setGeometry(rect());
        shade.setObjectName("shade");
        shade.setStyleSheet("#shade {background:rgba(0,0,0,170);border-radius:34px;}");
        shade.setContextMenuPolicy(Qt::PreventContextMenu);
        shade.show();
        QDialog dialog(&shade);
        dialog.setWindowFlags(Qt::Widget);
        dialog.setObjectName("picker");
        constexpr int margin=16,applyWidth=129;
        dialog.setGeometry(margin,(height()-372)/2,width()-2*margin,372);
        const int contentWidth=dialog.width()-2*margin;
        const int rightEdge=dialog.width()-margin;
        auto title=new QLabel(uiText("Custom color"),&dialog);
        title->setStyleSheet("font-size:19px;font-weight:500");
        title->setGeometry(23,14,300,40);
        auto cancel=circle(&dialog,"close",uiText("Close"),rightEdge-40,14);
        auto plane=new ColorPlane;
        plane->setParent(&dialog);
        plane->setGeometry(margin,66,contentWidth,204);
        plane->setCursor(Qt::CrossCursor);
        plane->setFocusPolicy(Qt::StrongFocus);
        plane->setAccessibleName(uiText("Saturation and brightness"));
        const QColor initial=customColor.isValid()?customColor:draft.color;
        plane->load(initial);
        auto hue=new QSlider(Qt::Horizontal,&dialog);
        hue->setAccessibleName(uiText("Hue"));
        hue->setGeometry(margin,277,contentWidth,28);
        hue->setRange(0,359);hue->setValue(plane->hue);
        hue->setStyleSheet(R"(
            QSlider::groove:horizontal {height:8px;border-radius:4px;background:qlineargradient(x1:0,y1:0,x2:1,y2:0,
            stop:0 #ff3333,stop:.166 #ffff33,stop:.333 #33ff33,stop:.5 #33ffff,stop:.666 #3333ff,stop:.833 #ff33ff,stop:1 #ff3333);}
            QSlider::sub-page:horizontal {background:transparent;}
            QSlider::handle:horizontal {width:13px;border:2px solid white;border-radius:8px;margin:-5px 0;background:#222;}
        )");
        auto input=new QLineEdit(&dialog);
        input->setGeometry(margin,312,contentWidth-applyWidth-8,44);
        input->setTextMargins(38,0,0,0);
        input->setMaxLength(7);
        auto chip=new QLabel(input);
        chip->setGeometry(12,12,19,19);
        auto apply=button(&dialog,uiText("Apply"),"primary",{rightEdge-applyWidth,312,applyWidth,44});
        apply->setDefault(true);
        auto refresh=[&]{
            auto value=plane->color().name().toUpper();
            input->setText(value);
            chip->setStyleSheet("border-radius:9px;background:"+value);
            apply->setEnabled(true);
        };
        plane->changed=refresh;
        input->setText(initial.name().toUpper());
        chip->setStyleSheet("border-radius:9px;background:"+initial.name());
        connect(hue,&QSlider::valueChanged,&dialog,[&](int n){
            plane->hue=n;
            plane->adjust(plane->sat?plane->sat:191,plane->val?plane->val:217);
        });
        connect(input,&QLineEdit::textEdited,&dialog,[&](QString s){
            if(!s.startsWith('#'))s.prepend('#');
            QColor c(s);
            apply->setEnabled(s.size()==7 && c.isValid());
            if(!apply->isEnabled())return;
            plane->load(c);
            QSignalBlocker block(hue);
            hue->setValue(plane->hue);
            chip->setStyleSheet("border-radius:9px;background:"+c.name());
        });
        connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
        connect(apply,&QPushButton::clicked,&dialog,&QDialog::accept);
        openPicker=&dialog;
        for(auto child:findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
            if(child!=&shade)child->setEnabled(false);
        QEventLoop loop;
        connect(&dialog,&QDialog::finished,&loop,&QEventLoop::quit);
        dialog.show();
        plane->setFocus();
        loop.exec();
        openPicker=nullptr;
        for(auto child:findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
            child->setEnabled(true);
        if(dialog.result()==QDialog::Accepted && apply->isEnabled()){
            QString code=input->text();
            setCustomColor(QColor(code.startsWith('#')?code:"#"+code));
        }
        save->setDefault(true);
    }
public:
    void reject()override{
        if(openPicker)openPicker->reject();
        else QDialog::reject();
    }

private:
    void paletteControls(){
        int i=0;
        for(QString code:QStringList{"#0088ff","#895aff","#ff5591","#ff683d","#ffca40","#27d79c","#4a5967"}){
            auto b=button(pages[1],"","swatch",{4+i++*53,15,38,38});
            colors[code]=b;
            b->setAccessibleName(code);b->setToolTip(code);
            b->setStyleSheet("background:"+code+";border-radius:19px");
            b->setIconSize({22,22});
            connect(b,&QPushButton::clicked,this,[this,code]{setColor(QColor(code));});
        }
        custom=button(pages[1],"","circle",{368,11,46,46});
        custom->setObjectName("custom-color");
        custom->setToolTip(uiText("Custom color"));custom->setAccessibleName(uiText("Custom color"));
        custom->setIcon(glyph("palette"));custom->setIconSize({19,19});
        connect(custom,&QPushButton::clicked,this,[this]{
            if(customColor.isValid() && !customSelected)setColor(customColor,true);
            else picker();
        });
        auto label=new QLabel(uiText("Color code"),pages[1]);
        label->setProperty("muted",true);
        label->setGeometry(6,80,150,36);
        hex=new QLineEdit(pages[1]);
        hex->setObjectName("hex");
        hex->setGeometry(290,80,118,36);
        hex->setAlignment(Qt::AlignCenter);
        hex->setAccessibleName(uiText("Color code"));
        hex->setMaxLength(7);
        hex->installEventFilter(this);
        hex->setValidator(new QRegularExpressionValidator(QRegularExpression("#?[a-fA-F0-9]{6}"),hex));
        connect(hex,&QLineEdit::textEdited,this,[this](QString s){
            hex->setStyleSheet(hex->hasAcceptableInput()?"":"border:1px solid #ff756f");
            if(hex->hasAcceptableInput())setCustomColor(QColor(s.startsWith('#')?s:"#"+s));
        });
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==nameField && event->type()==QEvent::KeyPress){
            int key=static_cast<QKeyEvent*>(event)->key();
            if(key==Qt::Key_Escape || key==Qt::Key_Return || key==Qt::Key_Enter){
                if(key==Qt::Key_Escape)nameField->setText(nameDraft);
                finishRename();
                return true;
            }
        }
        if(object==hex && event->type()==QEvent::FocusOut){
            hex->setText(draft.color.name().toUpper());
            hex->setStyleSheet("");
        }
        if(object==hex && event->type()==QEvent::KeyPress){
            auto key=static_cast<QKeyEvent*>(event)->key();
            if(key==Qt::Key_Return || key==Qt::Key_Enter){hex->clearFocus();return true;}
        }
        return QDialog::eventFilter(object,event);
    }

    void showName(){
        title->ensurePolished();
        petLabel->ensurePolished();
        const auto metrics=title->fontMetrics();
        int gap=metrics.horizontalAdvance(' ');
        int labelWidth=petLabel->fontMetrics().horizontalAdvance(petLabel->text())+3;
        int available=310-gap-labelWidth;
        title->setText(metrics.elidedText(nameDraft,Qt::ElideRight,available));
        int width=qMin(available,metrics.horizontalAdvance(title->text()));
        title->setGeometry(russianUi()?74+labelWidth+gap:74,18,width+2,40);
        petLabel->setGeometry(russianUi()?74:74+width+gap,18,labelWidth,40);
        title->show();
    }

    void finishRename(){
        if(nameField->isHidden())return;
        nameDraft=petName();
        // Hiding a focused field moves focus to the next button (Close).
        QSignalBlocker block(nameField);
        nameField->clearFocus();
        nameField->setText(nameDraft);
        nameField->hide();
        showName();
    }

    void setCustomColor(QColor color){
        customColor=color;
        settings.setValue("customColor",color.name());
        setColor(color,true);
    }

    void setColor(QColor color,bool fromPalette=false){
        customSelected=fromPalette;
        Look next=draft;
        next.color=color;
        edit(next);
    }

    void refreshIcons(bool recolor){
        const auto &look=draft;
        for(int g=0;g<5;++g){
            options[g].value(look.keys[g])->setChecked(true);
            for(auto key:keys[g]){
                auto b=options[g][key];
                if(g<2 || (g==2 && recolor))b->setIcon(thumbnail(g,key,b->isChecked()));
                if(g==4 && key!="random")
                    b->findChild<QLabel*>()->setPixmap(thumbnail(g,key,b->isChecked()).pixmap(34,34));
            }
        }
        if(section==0 || section==2)arrangeGallery(section/2);
        QColor swatch=colors.contains(look.color.name())?QColor(light?"#ededf1":"#232323"):look.color;
        if(customColor.isValid())swatch=customColor;
        custom->setIcon(glyph("palette",qGray(swatch.rgb())>155?Qt::black:Qt::white));
        custom->setStyleSheet("border-radius:23px;background:"+swatch.name());
    }
    void display(const Look &look){
        bool resized=draft.size!=look.size;
        bool recolor=draft.color!=look.color || options[2].first()->icon().isNull();
        if(draft.color!=look.color && !colors.contains(look.color.name()))
            customSelected=look.color==customColor;
        else if(look.color!=customColor)customSelected=false;
        draft=look;
        refreshIcons(recolor);
        syncingSliders=true;
        sliders[0]->setValue(look.width);
        sliders[1]->setValue(look.face);
        sliders[2]->setValue(look.size);
        menuSize->setValue(look.size);
        syncingSliders=false;
        if(resized && section==0)arrange();
        hex->setStyleSheet("");
        hex->setText(look.color.name().toUpper());
        for(auto it=colors.begin();it!=colors.end();++it)
            it.value()->setIcon(!customSelected && it.key()==look.color.name()?glyph("check",qGray(look.color.rgb())>155?Qt::black:Qt::white):QIcon());
        undo->setEnabled(cursor>0);
        redo->setEnabled(cursor+1<history.size());
        opacity[0]->setOpacity(undo->isEnabled()?1:.35);
        opacity[1]->setOpacity(redo->isEnabled()?1:.35);
        preview.apply(look);
    }
    void edit(Look next){
        auto &old=history[cursor];
        if(old.keys!=next.keys || old.color!=next.color || old.width!=next.width ||
           old.face!=next.face || old.size!=next.size){
            history.resize(cursor+1);
            history.append(next);
            if(history.size()>100)history.removeFirst();
            cursor=history.size()-1;
        }
        display(next);
    }

    void randomize(){
        Look next=draft;
        auto pick=[](QStringList pool){return pool[QRandomGenerator::global()->bounded(int(pool.size()))];};
        auto shapes=options[0].keys(), eyes=options[1].keys();
        shapes.removeAll("arch");
        for(int i=cursor;i>=0 && i>=cursor-3;--i)shapes.removeAll(history[i].keys[0]);
        eyes.removeAll(next.keys[1]);
        next.keys[0]=pick(shapes);
        next.keys[1]=pick(eyes);
        next.keys[2]=pick(options[2].keys());
        QStringList pool={"#0088ff","#ff925e","#a07bfa","#748bb4","#27d79c","#f772a5",
                          "#5e75f6","#f3bb64","#69ceec","#a2dc7d","#d6646b","#7d6fe2"};
        pool.removeAll(next.color.name());
        next.color=QColor(pick(pool));
        edit(next);
    }

public:
    Look draft;
    Portrait preview;
    QSlider *sliders[3];
    QPushButton *save;
    bool supports(int i,const QString &key)const{return options[i].contains(key);}
    QString petName()const{
        QString value=nameField->text().trimmed();
        return value.isEmpty()?nameDraft:value;
    }
    void resetDraft(const Look &look,const QString &name){
        nameDraft=name.trimmed();
        if(nameDraft.isEmpty() || nameDraft=="Вайб Пэт" || nameDraft=="Vibe Pet")nameDraft="Vibe";
        nameField->hide();
        nameField->setText(nameDraft);
        showName();
        expanded=false;
        tabs->findChild<QPushButton*>("tab-0")->click();
        arrange();
        customSelected=look.color==customColor;
        history={look};
        cursor=0;
        display(look);
    }

    explicit PetEditor(QSettings &config):settings(config),customColor(config.value("customColor").toString()){
        setWindowFlags(Qt::Window|Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        syncTheme();
#if QT_VERSION >= QT_VERSION_CHECK(6,5,0)
        connect(qApp->styleHints(),&QStyleHints::colorSchemeChanged,this,&PetEditor::syncTheme);
#endif
        setWindowTitle("Vibe Pets");

        setFixedSize(460,qBound(600,screen()->availableGeometry().height()-80,620));
        auto rename=circle(this,"pencil",uiText("Rename pet"),23,18);
        rename->setObjectName("rename");
        title=new QLabel(this);
        title->setTextFormat(Qt::PlainText);
        title->setObjectName("title");
        petLabel=new QLabel(uiText("Pet"),this);
        petLabel->setObjectName("petLabel");
        nameField=new QLineEdit(this);
        nameField->setObjectName("petName");
        nameField->setAccessibleName(uiText("Pet name"));
        auto positionNameField=[this]{
            int width=qBound(74,nameField->fontMetrics().horizontalAdvance(nameField->text())+28,310-petLabel->width());
            nameField->setGeometry(russianUi()?78+petLabel->width():70,18,width,40);
            petLabel->move(russianUi()?74:78+width,18);
        };
        connect(nameField,&QLineEdit::textEdited,this,positionNameField);
        nameField->installEventFilter(this);
        nameField->hide();
        connect(rename,&QPushButton::clicked,this,[this,positionNameField]{
            if(nameField->isVisible()){finishRename();return;}
            title->hide();
            nameField->setText(nameDraft);
            nameField->show();
            positionNameField();
            nameField->setFocus();
            nameField->selectAll();
        });
        connect(nameField,&QLineEdit::editingFinished,this,&PetEditor::finishRename);
        auto closeButton=circle(this,"close",uiText("Close"),397,18);
        closeButton->setObjectName("closeEditor");
        connect(closeButton,&QPushButton::clicked,this,&QDialog::reject);
        preview.setParent(this);
        preview.setMinimumSize(0,0);preview.setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        preview.setCursor(Qt::PointingHandCursor);
        preview.setToolTip(uiText("Test reaction"));
        shuffle=circle(this,"dice",uiText("Random avatar"),0,0);
        shuffle->setObjectName("shuffle");
        connect(shuffle,&QPushButton::clicked,this,&PetEditor::randomize);
        tabs=new QWidget(this);
        tabs->setObjectName("tabs");
        tabs->resize(414,44);
        indicator=new QWidget(tabs);
        constexpr int tabWidths[]={76,76,76,81,97};
        int tabX=4;
        indicator->setObjectName("marker");
        slide=new QPropertyAnimation(indicator,"geometry",this);
        slide->setDuration(320);slide->setEasingCurve(QEasingCurve::OutCubic);
        auto group=new QButtonGroup(this);
        int i=0;
        for(QString name:QStringList{uiText("Shape"),uiText("Color"),uiText("Eyes"),uiText("Texture"),uiText("Animations")}){
            auto tab=button(tabs,name,"tab",{tabX,4,tabWidths[i],36});
            tabX+=tabWidths[i];
            if(!i)indicator->setGeometry(tab->geometry());
            tab->setObjectName("tab-"+QString::number(i));
            tab->setCheckable(true);
            group->addButton(tab,i);
            tab->setChecked(!i);
            pages[i++]=new QWidget(this);
        }
        connect(group,&QButtonGroup::idClicked,this,[this,group](int n){
            if(section==n)return;
            slide->stop();slide->setStartValue(indicator->geometry());
            slide->setEndValue(group->button(n)->geometry());slide->start();
            section=n;expanded=false;
            preview.mood.clear();
            arrange();
        });
        choices(0,0);
        sliders[0]=scale(pages[0],0,uiText("Width"),75,115);
        sliders[2]=scale(pages[0],2,uiText("Pet size"),64,216);
        paletteControls();
        choices(2,1);sliders[1]=scale(pages[2],1,uiText("Size"),65,115);
        choices(3,2);
        auto rest=new QLabel(uiText("Idle"),pages[4]);
        rest->setGeometry(6,0,190,18);
        auto reaction=new QLabel(uiText("On click"),pages[4]);
        reaction->setGeometry(6,76,240,36);
        choices(4,3);choices(4,4);

        footer=new QWidget(this);
        footer->setGeometry(23,height()-64,414,44);
        undo=circle(footer,"undo",uiText("Undo"),0,2);
        redo=circle(footer,"redo",uiText("Redo"),48,2);
        undo->setObjectName("undo");redo->setObjectName("redo");
        undo->setGraphicsEffect(opacity[0]=new QGraphicsOpacityEffect);
        redo->setGraphicsEffect(opacity[1]=new QGraphicsOpacityEffect);
        connect(undo,&QPushButton::clicked,this,[this]{display(history[--cursor]);});
        connect(redo,&QPushButton::clicked,this,[this]{display(history[++cursor]);});
        undo->setShortcut(QKeySequence::Undo);
        redo->setShortcut(QKeySequence::Redo);
        save=button(footer,uiText("Save"),"primary",{278,0,136,44});
        save->setDefault(true);

        // The context menu mirrors the size control on the shape tab.
        auto sizeAction=new QWidgetAction(&extras);
        auto container=new QWidget;
        container->setFixedSize(414,48);
        menuSize=scale(container,2,uiText("Pet size"),64,216);
        menuSize->parentWidget()->move(6,6);
        sizeAction->setDefaultWidget(container);
        extras.addAction(sizeAction);
        extras.addAction(uiText("Zipply"),options[0]["arch"],&QPushButton::click);
        extras.addAction(uiText("Quit"),qApp,&QApplication::quit);
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this](QPoint pos){if(!openPicker)extras.popup(mapToGlobal(pos));});
        auto shortcut=new QShortcut(QKeySequence("Ctrl+M"),this);
        connect(shortcut,&QShortcut::activated,this,[this]{if(!openPicker)extras.popup(mapToGlobal(rect().center()));});
        title->setToolTip(uiText("Right-click or press Ctrl+M to change pet size or quit"));
        arrange();
    }
};
