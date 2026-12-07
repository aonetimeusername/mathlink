#include "tasks.h"
#include <ctype.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define NUM "Number or fraction: -2, 0.5, 1/3"
#define FUN "Expression only: x^2+4, (2*x+1)/3"
#define DOM "As given, e.g. x>=2 or [-2,3]; else F4"
#define ABC "A*x+B*y=C; y=2*x+5: A=-2 B=1 C=5"
const task_info tasks[T_COUNT] = {
 [T_POINTS]={"Two points: line / distance / midpoint",4,{"x1","y1","x2","y2"},{NUM,NUM,NUM,NUM},0,true},
 [T_ENDPOINT]={"Missing endpoint B from A and midpoint M",4,{"A: x","A: y","Midpoint: x","Midpoint: y"},{NUM,NUM,NUM,NUM},0,true},
 [T_SLOPE]={"Line from gradient and a point",3,{"Gradient m","Point: x","Point: y"},{NUM,NUM,NUM},0,true},
 [T_GENERAL]={"Rearrange A*x+B*y=C / intercepts",3,{"A","B","C"},{ABC,ABC,ABC},0,true},
 [T_PARALLEL]={"Parallel through a point",5,{"Given line: A","Given line: B","Given line: C","New point: x","New point: y"},{ABC,ABC,ABC,NUM,NUM},0,true},
 [T_PERP]={"Perpendicular through a point",5,{"Given line: A","Given line: B","Given line: C","New point: x","New point: y"},{ABC,ABC,ABC,NUM,NUM},0,true},
 [T_INTERSECT]={"Intersection: two A*x+B*y=C lines",6,{"Line 1: A","Line 1: B","Line 1: C","Line 2: A","Line 2: B","Line 2: C"},{ABC,ABC,ABC,ABC,ABC,ABC},0,true},
 [T_EVAL]={"Evaluate / substitute into f",3,{"f(x) =","Input: a or algebraic expression","Given domain (optional)"},{FUN,"e.g. -2, 7, x+h, 2*x-1",DOM},4,false},
 [T_OUTPUT]={"Find input(s) from a given output",3,{"f(x) =","Output: solve f(x) =","Given domain (optional)"},{FUN,"e.g. 5; find ALL valid inputs",DOM},4,false},
 [T_FG]={"f(g(input)): g first, then f",4,{"f(x) =","g(x) =","Input (optional; blank means x)","Given domains (optional)"},{FUN,FUN,"e.g. 2, -1 or x; F4 for x","e.g. f: x>=0; g: x in R; else F4"},12,false},
 [T_GF]={"g(f(input)): f first, then g",4,{"f(x) =","g(x) =","Input (optional; blank means x)","Given domains (optional)"},{FUN,FUN,"e.g. 2, -1 or x; F4 for x","e.g. f: x>=0; g: x in R; else F4"},12,false},
 [T_FF]={"f(f(input)): apply f twice",3,{"f(x) =","Input (optional; blank means x)","Given domain (optional)"},{FUN,"e.g. 2 or x; F4 for x",DOM},6,false},
 [T_GG]={"g(g(input)): apply g twice",3,{"g(x) =","Input (optional; blank means x)","Given domain (optional)"},{FUN,"e.g. 2 or x; F4 for x",DOM},6,false},
 [T_INVERSE]={"Inverse function",3,{"f(x) =","Given domain (optional)","Evaluate inverse at (optional)"},{FUN,DOM,"e.g. 7; F4 to find formula only"},6,false},
 [T_DOMAIN]={"Domain and range: formula",2,{"f(x) =","Given domain (optional)"},{FUN,DOM},2,false},
 [T_RELATION]={"Domain / range / function: point set",1,{"Ordered pairs"},{"e.g. (-1,5),(0,4),(6,-1)"},0,false},
 [T_GRAPH_DOMAIN]={"Domain / range: describe the graph",1,{"Graph description (not a photo)"},{"Give endpoints, open/closed dots, arrows"},0,false},
 [T_QUADRATIC]={"Quadratic a*x^2+b*x+c, domain R",3,{"a","b","c"},{NUM,NUM,NUM},0,true},
 [T_GDC_FEATURES]={"GDC: roots, intercepts, turning points",2,{"f(x) =","Given interval (optional)"},{FUN,"e.g. -5<=x<=5; else F4"},2,false},
 [T_GDC_INTERSECT]={"GDC: intersection of two functions",3,{"f(x) =","g(x) =","Given interval (optional)"},{FUN,FUN,"e.g. -5<=x<=5; else F4"},4,false},
 [T_GDC_SOLVE]={"GDC: solve left side = right side",3,{"Left side =","Right side =","Given interval (optional)"},{FUN,"e.g. 0, 5, x+1","e.g. -5<=x<=5; else F4"},4,false}
};

/* Bounded exact rational arithmetic. An overflow is reported, never rounded
   into a different line or a false parallel/intersection classification. */
typedef struct { int64_t n,d; } rat;
static bool arithmetic_ok;
static int64_t magnitude(int64_t x) { return x<0?-x:x; }
static int64_t gcd64(int64_t a,int64_t b) { a=magnitude(a);b=magnitude(b);while(b){int64_t t=a%b;a=b;b=t;}return a?a:1; }
static rat bad(void) { arithmetic_ok=false;return (rat){0,0}; }
static rat q(int64_t n,int64_t d) {
    if(!d || n==INT64_MIN || d==INT64_MIN)return bad();
    if(d<0){n=-n;d=-d;}int64_t g=gcd64(n,d);return (rat){n/g,d/g};
}
static int64_t product(int64_t a,int64_t b) {
    int64_t v;if(__builtin_mul_overflow(a,b,&v)||v==INT64_MIN){arithmetic_ok=false;return 0;}return v;
}
static int64_t sum(int64_t a,int64_t b) {
    int64_t v;if(__builtin_add_overflow(a,b,&v)||v==INT64_MIN){arithmetic_ok=false;return 0;}return v;
}
static rat neg(rat a) { return q(-a.n,a.d); }
static rat add(rat a,rat b) {
    if(!a.d||!b.d)return bad();
    int64_t g=gcd64(a.d,b.d);
    int64_t n1=product(a.n,b.d/g),n2=product(b.n,a.d/g),d=product(a.d/g,b.d);
    return q(sum(n1,n2),d);
}
static rat sub(rat a,rat b) { return add(a,neg(b)); }
static rat mul(rat a,rat b) {
    if(!a.d||!b.d)return bad();
    int64_t g=gcd64(a.n,b.d),h=gcd64(b.n,a.d);
    int64_t n=product(a.n/g,b.n/h),d=product(a.d/h,b.d/g);return q(n,d);
}
static rat divide(rat a,rat b) { if(!b.n||!b.d)return bad();return mul(a,q(b.d,b.n)); }
static rat integer(int v) { return (rat){v,1}; }
static const char *fmt(rat a) {
    static char slots[16][48];static unsigned next;char *s=slots[next++%16];
    if(!a.d)snprintf(s,48,"[overflow]");
    else if(a.d==1)snprintf(s,48,"%lld",(long long)a.n);
    else snprintf(s,48,"%lld/%lld",(long long)a.n,(long long)a.d);
    return s;
}
static rat decimal(const char **p) {
    while(isspace((unsigned char)**p))(*p)++;
    int sign=1;if(**p=='+'||**p=='-'){if(**p=='-')sign=-1;(*p)++;}
    int digits=0,places=0;bool dot=false;int64_t n=0,d=1;
    while(isdigit((unsigned char)**p)||**p=='.'){
        char c=*(*p)++;if(c=='.'){if(dot)return bad();dot=true;continue;}
        if(++digits>12 || (dot && ++places>6))return bad();
        n=n*10+c-'0';if(dot)d*=10;
    }
    if(!digits || n>1000000000LL)return bad();
    return q(sign*n,d);
}
static rat parse_number(const char *text) {
    const char *p=text;rat a=decimal(&p);while(isspace((unsigned char)*p))p++;
    if(*p=='/'){p++;rat b=decimal(&p);a=divide(a,b);while(isspace((unsigned char)*p))p++;}
    if(*p)return bad();
    return a;
}
bool task_number_valid(const char *value) { arithmetic_ok=true;rat a=parse_number(value);return a.d&&arithmetic_ok; }

static void append(char *out,size_t cap,const char *format,...) {
    size_t n=strlen(out);if(n>=cap)return;
    va_list args;va_start(args,format);vsnprintf(out+n,cap-n,format,args);va_end(args);
}
static int64_t isqrt64(int64_t n) {
    int64_t lo=0,hi=n<3037000499LL?n:3037000499LL;
    while(lo<hi){int64_t m=lo+(hi-lo+1)/2;if(m<=n/m)lo=m;else hi=m-1;}return lo;
}
static bool rational_sqrt(rat a,rat *result) {
    if(!a.d||a.n<0)return false;
    int64_t n=isqrt64(a.n),d=isqrt64(a.d);
    if(n*n!=a.n||d*d!=a.d)return false;
    *result=q(n,d);return true;
}
static void line(char *out,size_t size,rat a,rat b,rat c) {
    if(!a.n&&!b.n){append(out,size,c.n?"No points satisfy this equation.\n":"All points satisfy this equation.\n");return;}
    if(!b.n){append(out,size,"Vertical line: x=%s\nGradient is undefined.\nNo unique y=mx+c form.\n",fmt(divide(c,a)));return;}
    rat m=divide(neg(a),b),y=divide(c,b);
    append(out,size,"m=-A/B=%s\nc=C/B=%s\nANSWER: y=(%s)*x+(%s)\nY-intercept: (0,%s)\n",fmt(m),fmt(y),fmt(m),fmt(y),fmt(y));
    if(a.n)append(out,size,"X-intercept: (%s,0)\n",fmt(divide(c,a)));
    else append(out,size,c.n?"Horizontal line; no x-intercept.\n":"Horizontal y=0; every point is on x-axis.\n");
}

bool task_prompt(task_id id,const char v[][TASK_VALUE],char *out,size_t size) {
    if(id<0||id>=T_COUNT||size<2)return false;
    out[0]=0;
    const char *end=" Show concise working, final answer and a check. Use exact values unless a rounding precision is given.";
    switch(id){
    case T_POINTS:snprintf(out,size,"Find gradient, equation of line, distance and midpoint for A=(%s,%s), B=(%s,%s).",v[0],v[1],v[2],v[3]);break;
    case T_ENDPOINT:snprintf(out,size,"Find endpoint B given A=(%s,%s) and midpoint M=(%s,%s).",v[0],v[1],v[2],v[3]);break;
    case T_SLOPE:snprintf(out,size,"Find line with gradient (%s) through (%s,%s).",v[0],v[1],v[2]);break;
    case T_GENERAL:snprintf(out,size,"Rearrange (%s)*x+(%s)*y=(%s) into y=mx+c if possible; identify gradient and both intercepts.",v[0],v[1],v[2]);break;
    case T_PARALLEL:case T_PERP:snprintf(out,size,"Find line %s to (%s)*x+(%s)*y=(%s), through (%s,%s).",id==T_PARALLEL?"parallel":"perpendicular",v[0],v[1],v[2],v[3],v[4]);break;
    case T_INTERSECT:snprintf(out,size,"Find intersection of (%s)*x+(%s)*y=(%s) and (%s)*x+(%s)*y=(%s). Check both equations and handle coincident/parallel lines.",v[0],v[1],v[2],v[3],v[4],v[5]);break;
    case T_EVAL:case T_OUTPUT:snprintf(out,size,"f(x)=%s. %s (%s). Given domain: %s.",v[0],id==T_EVAL?"Find f at input":"Find ALL valid x such that f(x)=",v[1],v[2][0]?v[2]:"not stated; use natural real domain");break;
    case T_FG:case T_GF:snprintf(out,size,"f(x)=%s; g(x)=%s. Find %s(%s)). State inner function first; simplify and check composition domain. Given domains: %s.",v[0],v[1],id==T_FG?"f(g":"g(f",v[2][0]?v[2]:"x",v[3][0]?v[3]:"not stated; natural real domains");break;
    case T_FF:case T_GG:snprintf(out,size,"%s(x)=%s. Find %s(%s(%s)). Simplify and check composition domain. Given domain: %s.",id==T_FF?"f":"g",v[0],id==T_FF?"f":"g",id==T_FF?"f":"g",v[1][0]?v[1]:"x",v[2][0]?v[2]:"not stated; natural real domain");break;
    case T_INVERSE:snprintf(out,size,"f(x)=%s. Given domain: %s. Find f^-1(x) by swapping x,y and solving. State inverse domain and range; check one-to-one and do not silently choose a branch.",v[0],v[1][0]?v[1]:"not stated; natural real domain");if(v[2][0])append(out,size," Also evaluate f^-1(%s).",v[2]);break;
    case T_DOMAIN:snprintf(out,size,"Find real domain and range of f(x)=%s. Given domain restriction: %s. Show boundary/turning-point checks.",v[0],v[1][0]?v[1]:"none stated; use natural real domain");break;
    case T_RELATION:snprintf(out,size,"Relation given by ordered pairs: %s. State distinct domain values, distinct range values, and whether it is a function. Check repeated inputs with different outputs.",v[0]);break;
    case T_GRAPH_DOMAIN:snprintf(out,size,"A graph is described as follows: %s. Determine domain and range, and whether it is a function if enough information. Use open/closed endpoints and arrows. You have no image: ask for missing graph features; do not invent them.",v[0]);break;
    case T_QUADRATIC:snprintf(out,size,"For y=(%s)*x^2+(%s)*x+(%s), domain R: use quadratic formula to find roots, complete the square, find vertex and intercepts, domain/range, and outline fx-CG50 checks. Keep exact values; add root approximations to 2dp.",v[0],v[1],v[2]);break;
    case T_GDC_FEATURES:snprintf(out,size,"Using Casio fx-CG50 GDC for f(x)=%s: find roots, x/y-intercepts and turning points. Give suitable window, buttons and numerical results. Requested interval: %s.",v[0],v[1][0]?v[1]:"not stated");break;
    case T_GDC_INTERSECT:case T_GDC_SOLVE:snprintf(out,size,"Using Casio fx-CG50, %s f(x)=%s and g(x)=%s. Requested interval: %s. Give Y1/Y2 entries, suitable window, button steps and numerical results; verify solutions are in both domains.",id==T_GDC_INTERSECT?"find intersections of":"solve f(x)=g(x) for",v[0],v[1],v[2][0]?v[2]:"not stated");break;
    default:return false;
    }
    append(out,size,"%s",end);return strlen(out)+1<size;
}

int task_calculate(task_id id,const char v[][TASK_VALUE],char *out,size_t size) {
    if(id<0||id>=T_COUNT||!tasks[id].numeric)return 0;
    arithmetic_ok=true;rat p[6];out[0]=0;
    for(int i=0;i<tasks[id].count;i++){p[i]=parse_number(v[i]);if(!arithmetic_ok)goto overflow;}
    append(out,size,"OFFLINE - exact arithmetic\n%s\n\n",tasks[id].title);
    if(id==T_POINTS){
        rat dx=sub(p[2],p[0]),dy=sub(p[3],p[1]);
        rat mx=divide(add(p[0],p[2]),integer(2)),my=divide(add(p[1],p[3]),integer(2));
        rat d2=add(mul(dx,dx),mul(dy,dy)),distance;
        append(out,size,"dx=x2-x1=%s\ndy=y2-y1=%s\nMidpoint=((x1+x2)/2,(y1+y2)/2)\nM=(%s,%s)\nd=sqrt(dx^2+dy^2)\n",fmt(dx),fmt(dy),fmt(mx),fmt(my));
        if(rational_sqrt(d2,&distance))append(out,size,"Distance=%s\n",fmt(distance));
        else append(out,size,"Distance=sqrt(%s)\n",fmt(d2));
        if(!dx.n&&!dy.n)append(out,size,"Same point: no unique line or gradient.\n");
        else {append(out,size,"\nLine: m=dy/dx (unless dx=0)\n");line(out,size,dy,neg(dx),sub(mul(dy,p[0]),mul(dx,p[1])));}
    } else if(id==T_ENDPOINT){
        append(out,size,"M=(A+B)/2 -> B=2*M-A\nBx=2*Mx-Ax=%s\nBy=2*My-Ay=%s\n",fmt(sub(mul(integer(2),p[2]),p[0])),fmt(sub(mul(integer(2),p[3]),p[1])));
    } else if(id==T_SLOPE){
        rat c=sub(p[2],mul(p[0],p[1]));
        append(out,size,"y-y1=m*(x-x1)\nc=y1-m*x1=%s\n",fmt(c));line(out,size,neg(p[0]),integer(1),c);
    } else if(id==T_GENERAL)line(out,size,p[0],p[1],p[2]);
    else if(id==T_PARALLEL||id==T_PERP){
        if(!p[0].n&&!p[1].n){append(out,size,"Given equation is not a line (A=B=0).\n");}
        else {
            rat a=id==T_PARALLEL?p[0]:p[1],b=id==T_PARALLEL?p[1]:neg(p[0]);
            rat c=add(mul(a,p[3]),mul(b,p[4]));
            append(out,size,id==T_PARALLEL?"Keep A,B; choose C so point lies on line.\n":"New normal (B,-A); works for vertical/horizontal too.\n");
            append(out,size,"(%s)*x+(%s)*y=%s\n",fmt(a),fmt(b),fmt(c));line(out,size,a,b,c);
            if(id==T_PARALLEL&&!sub(c,p[2]).n)append(out,size,"This is the SAME line: point already lies on it.\n");
        }
    } else if(id==T_INTERSECT){
        if((!p[0].n&&!p[1].n)||(!p[3].n&&!p[4].n))append(out,size,"A=B=0: at least one equation is not a line.\n");
        else {
            rat det=sub(mul(p[0],p[4]),mul(p[3],p[1]));
            rat nx=sub(mul(p[2],p[4]),mul(p[5],p[1]));
            rat ny=sub(mul(p[0],p[5]),mul(p[3],p[2]));
            append(out,size,"D=A1*B2-A2*B1=%s\n",fmt(det));
            if(!det.n)append(out,size,(!nx.n&&!ny.n)?"Same line: infinitely many intersections.\n":"Distinct parallel lines: NO intersection.\n");
            else {
                rat x=divide(nx,det),y=divide(ny,det);
                append(out,size,"x=(C1*B2-C2*B1)/D=%s\ny=(A1*C2-A2*C1)/D=%s\nANSWER: (%s,%s)\n",fmt(x),fmt(y),fmt(x),fmt(y));
                append(out,size,"Check line 1: %s = %s\nCheck line 2: %s = %s\n",fmt(add(mul(p[0],x),mul(p[1],y))),fmt(p[2]),fmt(add(mul(p[3],x),mul(p[4],y))),fmt(p[5]));
            }
        }
    } else if(id==T_QUADRATIC){
        if(!p[0].n){append(out,size,"a=0: this is linear, not quadratic.\n");line(out,size,p[1],integer(-1),neg(p[2]));}
        else {
            rat h=divide(neg(p[1]),mul(integer(2),p[0]));
            rat k=add(add(mul(p[0],mul(h,h)),mul(p[1],h)),p[2]);
            rat d=sub(mul(p[1],p[1]),mul(integer(4),mul(p[0],p[2]))),root;
            append(out,size,"h=-b/(2a)=%s\nk=f(h)=%s\nVertex=(%s,%s), %s\n",fmt(h),fmt(k),fmt(h),fmt(k),p[0].n>0?"minimum":"maximum");
            append(out,size,"Completed square:\ny=(%s)*(x-(%s))^2+(%s)\nDomain: R\nRange: y%s%s\nY-intercept: (0,%s)\n",fmt(p[0]),fmt(h),fmt(k),p[0].n>0?">=":"<=",fmt(k),fmt(p[2]));
            append(out,size,"D=b^2-4ac=%s\nx=(-b +/- sqrt(D))/(2a)\n",fmt(d));
            if(d.n<0)append(out,size,"D<0: NO real roots or x-intercepts.\n");
            else if(rational_sqrt(d,&root)){
                rat x1=divide(add(neg(p[1]),root),mul(integer(2),p[0]));
                rat x2=divide(sub(neg(p[1]),root),mul(integer(2),p[0]));
                append(out,size,"Roots: x=%s%s",fmt(x1),d.n?" or ":" (double root)\n");
                if(d.n)append(out,size,"%s\n",fmt(x2));
            } else append(out,size,"Roots exactly:\nx= (-(%s) +/- sqrt(%s))/(2*(%s))\nF1: decimal roots and explanation on Mac.\n",fmt(p[1]),fmt(d),fmt(p[0]));
            append(out,size,"GDC: GRAPH -> Y1 -> DRAW\nSHIFT F5: ROOT / MAX / MIN.\n");
        }
    }
    if(!arithmetic_ok)goto overflow;
    return 1;
overflow:
    snprintf(out,size,"Exact offline arithmetic limit reached.\nUse smaller numbers, or F1 to ask the Mac model.\nNo rounded or incomplete result is being used.");return -1;
}
