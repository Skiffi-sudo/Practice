#include <iostream>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#endif

const double EPS = 1e-9;

// ----------------------------- Базовый геометрический объект -----------------------------

class GeomObject { public: virtual ~GeomObject() {} };

// ----------------------------- Вектор и точка в 3D -----------------------------

class Vector3 : public GeomObject {
public:
    double x,y,z;
    Vector3(double xx=0,double yy=0,double zz=0):x(xx),y(yy),z(zz){}
    Vector3 operator+(const Vector3& v) const { return Vector3(x+v.x,y+v.y,z+v.z); }
    Vector3 operator-(const Vector3& v) const { return Vector3(x-v.x,y-v.y,z-v.z); }
    Vector3 operator*(double k) const { return Vector3(x*k,y*k,z*k); }
    double dot(const Vector3& v) const { return x*v.x+y*v.y+z*v.z; }
    Vector3 cross(const Vector3& v) const {
        return Vector3(y*v.z-z*v.y, z*v.x-x*v.z, x*v.y-y*v.x);
    }
    double length() const { return std::sqrt(dot(*this)); }
};

class Point3 : public Vector3 {
public:
    Point3(double xx=0,double yy=0,double zz=0):Vector3(xx,yy,zz){}
    Point3(const Vector3& v):Vector3(v){}
};

// ----------------------------- Прямая в 3D -----------------------------

class Line3 : public GeomObject {
    Point3 p1,p2;
public:
    Line3(const Point3& a=Point3(),const Point3& b=Point3()):p1(a),p2(b){}
    const Point3& A() const { return p1; }
    const Point3& B() const { return p2; }
    Vector3 dir() const { return p2 - p1; }
};

// ----------------------------- Типы отношений и результат -----------------------------

enum RelationType { REL_INTERSECT, REL_PARALLEL, REL_SKEW, REL_SAME };

class RelationResult {
public:
    RelationType type;
    Point3 point;
    double distance;
    Line3 perp;
    RelationResult():type(REL_SAME),point(),distance(0),perp(){}
};

// ----------------------------- Пара прямых (агрегация) -----------------------------

class LinePair {
    const Line3* l1;
    const Line3* l2;
public:
    LinePair(const Line3* a,const Line3* b):l1(a),l2(b){}
    const Line3& first() const { return *l1; }
    const Line3& second() const { return *l2; }
};

// ----------------------------- Калькулятор отношения прямых -----------------------------

class LineRelationCalculator {
    static bool solve2(double a11,double a12,double a21,double a22,
                       double b1,double b2,double &x,double &y){
        double D=a11*a22-a12*a21;
        if(std::fabs(D)<EPS){x=0;y=0;return false;}
        x=(b1*a22-a12*b2)/D;
        y=(a11*b2-b1*a21)/D;
        return true;
    }
    static bool intersect(const Line3& l1,const Line3& l2,Point3& p){
        Vector3 v1=l1.dir(),v2=l2.dir(),w0=l2.A()-l1.A();
        Vector3 c=v1.cross(v2);
        double ax=std::fabs(c.x),ay=std::fabs(c.y),az=std::fabs(c.z);
        double t=0,s=0; bool ok;
        if(ax>=ay && ax>=az)
            ok=solve2(v1.y,-v2.y,v1.z,-v2.z,w0.y,w0.z,t,s);
        else if(ay>=ax && ay>=az)
            ok=solve2(v1.x,-v2.x,v1.z,-v2.z,w0.x,w0.z,t,s);
        else
            ok=solve2(v1.x,-v2.x,v1.y,-v2.y,w0.x,w0.y,t,s);
        if(!ok) return false;
        Point3 p1=l1.A()+v1*t;
        Point3 p2=l2.A()+v2*s;
        Vector3 d=p1-p2;
        if(d.length()>EPS) return false;
        p=p1; return true;
    }
    static void skewData(const Line3& l1,const Line3& l2,RelationResult& res){
        Vector3 u=l1.dir(),v=l2.dir(),w0=l1.A()-l2.A();
        double a=u.dot(u),b=u.dot(v),c=v.dot(v);
        double d=u.dot(w0),e=v.dot(w0);
        double t=0,s=0;
        bool ok=solve2(a,-b,b,-c,-d,-e,t,s);
        if(!ok){res.distance=0; res.perp=Line3(l1.A(),l1.A()); return;}
        Point3 p1=l1.A()+u*t;
        Point3 p2=l2.A()+v*s;
        Vector3 seg=p2-p1;
        res.distance=seg.length();
        res.perp=Line3(p1,p2);
    }
public:
    static void analyze(const LinePair& pair,RelationResult& res){
        const Line3 &l1=pair.first(),&l2=pair.second();
        Vector3 v1=l1.dir(),v2=l2.dir();
        Vector3 c=v1.cross(v2);
        if(c.length()<EPS){
            Vector3 w=l2.A()-l1.A();
            if(v1.cross(w).length()<EPS){res.type=REL_SAME; res.distance=0; return;}
            res.type=REL_PARALLEL;
            res.distance=v1.cross(w).length()/v1.length();
            return;
        }
        Point3 p;
        if(intersect(l1,l2,p)){res.type=REL_INTERSECT; res.point=p; return;}
        res.type=REL_SKEW; skewData(l1,l2,res);
    }
};

// ----------------------------- Точка входа -----------------------------

int main(){
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);   // <= чтобы подсказки выводились ДО ввода

    std::cout<<"Эта программа определяет взаимное расположение двух прямых в пространстве.\n";
    std::cout<<"Каждая прямая задаётся двумя точками (x, y, z).\n";
    std::cout<<"Координаты можно вводить через пробел или с новой строки.\n\n";

    double x1,y1,z1,x2,y2,z2;
    std::cout<<"Первая прямая.\n  Первая точка (x1 y1 z1): ";
    std::cin>>x1>>y1>>z1;
    std::cout<<"  Вторая точка (x2 y2 z2): ";
    std::cin>>x2>>y2>>z2;
    Point3 A1(x1,y1,z1),B1(x2,y2,z2);

    std::cout<<"\nВторая прямая.\n  Первая точка (x1 y1 z1): ";
    std::cin>>x1>>y1>>z1;
    std::cout<<"  Вторая точка (x2 y2 z2): ";
    std::cin>>x2>>y2>>z2;
    Point3 A2(x1,y1,z1),B2(x2,y2,z2);

    Line3 L1(A1,B1),L2(A2,B2);
    if(L1.dir().length()<EPS||L2.dir().length()<EPS){
        std::cout<<"Одна из прямых задана некорректно: точки совпадают.\n";
        return 0;
    }

    LinePair pair(&L1,&L2);
    RelationResult res;
    LineRelationCalculator::analyze(pair,res);

    if(res.type==REL_SAME)
        std::cout<<"Прямые совпадают.\n";
    else if(res.type==REL_PARALLEL)
        std::cout<<"Прямые параллельны. Расстояние между ними = "<<res.distance<<"\n";
    else if(res.type==REL_INTERSECT)
        std::cout<<"Прямые пересекаются в точке ("<<res.point.x<<","<<res.point.y
                 <<","<<res.point.z<<").\n";
    else{
        Vector3 d=res.perp.dir(); Point3 p0=res.perp.A();
        std::cout<<"Прямые скрещиваются.\n";
        std::cout<<"Минимальное расстояние между ними = "<<res.distance<<"\n";
        std::cout<<"Общий перпендикуляр: X = ("<<p0.x<<","<<p0.y<<","<<p0.z
                 <<") + t*("<<d.x<<","<<d.y<<","<<d.z<<")\n";
    }
    return 0;
}