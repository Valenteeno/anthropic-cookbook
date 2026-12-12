// Behavioural tests for Fibonacci_Pro_26.mq5 (1.72.05), translated to fp5.cpp by translate.py.
#define TEST_OWN_XY
#define TEST_OWN_FILES
#define TEST_OWN_TIME
#define TEST_OWN_RATES
#define TEST_OWN_ALERTS
#define TEST_OWN_OBJGET
#define TEST_OWN_CANVAS
#define TEST_OWN_XYTP
#define TEST_OWN_MARKET
#define TEST_OWN_BARS
#define TEST_OWN_TEXTOUT
#define TEST_OWN_NAV
#define TEST_OWN_FONT
#include "fp5.cpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <algorithm>
#include <cstdlib>
#include <array>
#include "mql5_defaults.h"
#include "test_common.h"
// --- stubs the tests observe
string _Symbol="EURUSD";int _Digits=5;double _Point=0.00001;int _Period=PERIOD_H1;
// Line-canvas fills are recorded on demand, so a test can see which lines were drawn.
struct RecRect{int x0,y0,x1,y1;uint c;bool fill;};static std::vector<RecRect> g_rects;static bool g_rec=false;
void CCanvas::FillRectangle(int x1,int y1,int x2,int y2,uint c)
  {if(g_rec && (this==&g_line_canvas || this==&g_fill_canvas))g_rects.push_back({x1,y1,x2,y2,c,this==&g_fill_canvas});}
// Chart navigation, as a test sees it: the last scroll asked for, and the auto scroll switch.
static int g_nav_calls=0,g_nav_pos=-1,g_nav_shift=0;static bool g_autoscroll=true;
bool ChartNavigate(long,ENUM_CHART_POSITION p,int shift){g_nav_calls++;g_nav_pos=(int)p;g_nav_shift=shift;return true;}
bool ChartSetInteger(long,ENUM_CHART_PROPERTY_INTEGER p,long v){if(p==CHART_AUTOSCROLL)g_autoscroll=v!=0;return true;}
// Texts written on the line canvas, recorded with the fills.
struct RecText{int x,y;string t;};static std::vector<RecText> g_texts_out;
// ... and on the Stats window's body (1.72), when asked.
static std::vector<string> g_body_texts;static bool g_rec_body=false;
void CCanvas::TextOut(int x,int y,const string& t,uint,uint)
  {if(g_rec && this==&g_line_canvas)g_texts_out.push_back({x,y,t});if(g_rec_body && this==&g_ls_body)g_body_texts.push_back(t);}
static bool BodySaid(const string& t){for(auto& x:g_body_texts)if(x.find(t)!=string::npos)return true;return false;}
// A hover info's lines: one exactly so, or one that starts so (1.72.02).
static bool TipHas(MQLArr<string>& v,const string& t){for(auto& x:v.v)if(x==t)return true;return false;}
static bool TipStarts(MQLArr<string>& v,const string& t){for(auto& x:v.v)if(x.rfind(t,0)==0)return true;return false;}
// 1.72's defaults: the touch band from 1 pip (10% of ATR). The tests written for 1.72 keep them.
static void LSDefaults172(FPLSConfig& c){LSDefaults(c);c.band_pips=1;c.band_atr=10;}
// A settings file as 1.72 wrote it (schema 1: no text size).
static void LSWrite172(const string& name,FPLSConfig& c)
  {
   int f=FileOpen(name,FILE_WRITE|FILE_BIN);
   FileWriteInteger(f,FPLS_MAGIC);FileWriteInteger(f,1);
   FileWriteInteger(f,c.band_mode);FileWriteDouble(f,c.band_pips);FileWriteInteger(f,c.band_atr);FileWriteDouble(f,c.decide_pips);FileWriteInteger(f,c.decide_atr);
   FileWriteInteger(f,c.swing);FileWriteInteger(f,c.look);FileWriteInteger(f,c.react);FileWriteDouble(f,c.react_pips);FileWriteDouble(f,c.near_pips);FileWriteInteger(f,c.fail);FileWriteDouble(f,c.disp);
   FileWriteInteger(f,c.streak);FileWriteInteger(f,c.tf_mask);FileWriteInteger(f,c.gap_mask);FileWriteInteger(f,(c.marks?1:0)|(c.labels?2:0));FileWriteInteger(f,FPLS_END);
   FileClose(f);
  }
// Fonts set on the line canvas: how many were bold.
static int g_bold_sets=0,g_body_font=0;   // ... and the Stats body's last font size
bool CCanvas::FontSet(const string&,int size,uint flags,uint){if(flags==FW_BOLD)g_bold_sets++;if(this==&g_ls_body)g_body_font=size;return true;}
static int RowPieces(int y,int xa,int xb){int n=0;for(auto& r:g_rects)if(!r.fill && r.y0==y && r.y1==y && r.x1>=xa && r.x0<=xb)n++;return n;}
// Colour left on the shading canvas at (x,y): the last recorded fill there wins, as on a canvas.
static uint FillAt(int x,int y){uint c=0;for(auto& r:g_rects)if(r.fill && r.x0<=x && x<=r.x1 && r.y0<=y && y<=r.y1)c=r.c;return c;}
// Reference ARGB of an MQL colour (0x00BBGGRR) and reference "over" of two ARGB colours.
static uint RefARGB(color c,int a){return ((uint)a<<24)|((uint)(c&255)<<16)|((uint)((c>>8)&255)<<8)|(uint)((c>>16)&255);}
static uint RefOver(uint lower,uint upper)
  {
   double al=(lower>>24)/255.0,au=(upper>>24)/255.0,a=au+al*(1-au);
   uint out=(uint)std::lround(a*255)<<24;
   for(int sh=0;sh<=16;sh+=8){double c=(((upper>>sh)&255)*au+((lower>>sh)&255)*al*(1-au))/a;out|=(uint)std::lround(c)<<sh;}
   return out;
  }
static bool Near(uint a,uint b,int tol=2){for(int sh=0;sh<=24;sh+=8)if(std::abs((int)((a>>sh)&255)-(int)((b>>sh)&255))>tol)return false;return true;}
// Projection: 1 px per minute from g_xy_t0; price 1.2 at y=0, 3000 px per price unit.
static long g_xy_t0=0;
static datetime g_xy_tmax=0;   // > 0: times after it can't be placed (past the last candle)
bool ChartTimePriceToXY(long,int,datetime t,double p,int& x,int& y)
  {if(g_xy_tmax>0 && t>g_xy_tmax){x=0;y=0;return false;}x=(int)((t-g_xy_t0)/60);y=(int)std::lround((1.2-p)*3000);return true;}
bool ChartXYToTimePrice(long,int x,int y,int& s,datetime& t,double& p){s=0;t=(datetime)(g_xy_t0+60L*x);p=1.2-y/3000.0;return true;}
static std::vector<MqlRates> g_bars;
// M1 bars as given; M5 and H1 requests get them grouped (as the terminal builds them).
// M1 history can be cut off (g_m1_from), as a terminal's "Max bars in chart" does.
static datetime g_m1_from=0;
static datetime g_m5_from=0;   // M5 cut off the same way (with M1 cut too: no minutes at all)
// Line stats tests (1.72) read every timeframe; older tests read other ones as the M1 bars themselves.
static bool g_tf_real=false;
static long TfSec(ENUM_TIMEFRAMES tf)
  {
   if(!g_tf_real)return tf==PERIOD_H1?3600:(tf==PERIOD_M5?300:60);
   switch(tf){case PERIOD_M5:return 300;case PERIOD_M15:return 900;case PERIOD_M30:return 1800;case PERIOD_H1:return 3600;
              case PERIOD_H4:return 14400;case PERIOD_D1:return 86400;default:return 60;}
  }
int CopyRates(const string&,ENUM_TIMEFRAMES tf,datetime from,datetime to,MQLArr<MqlRates>& r)
  {
   r.v.clear();long sec=TfSec(tf);
   for(auto& b:g_bars)
     {
      if(tf==PERIOD_M1 && b.time<g_m1_from)continue;
      if(tf==PERIOD_M5 && b.time<g_m5_from)continue;
      long bt=(b.time/sec)*sec;
      if(bt<from || bt>to)continue;
      if(!r.v.empty() && r.v.back().time==bt){MqlRates& a=r.v.back();a.high=std::max(a.high,b.high);a.low=std::min(a.low,b.low);a.close=b.close;}
      else {MqlRates a=b;a.time=bt;r.v.push_back(a);}
     }
   return (int)r.v.size();
  }
// From a time backwards: the `count` bars up to the one at or before `start`, oldest first.
int CopyRates(const string& s,ENUM_TIMEFRAMES tf,datetime start,int count,MQLArr<MqlRates>& r)
  {
   MQLArr<MqlRates> all;CopyRates(s,tf,(datetime)0,start,all);
   r.v.clear();int n=(int)all.v.size();
   for(int i=std::max(0,n-count);i<n;i++)r.v.push_back(all.v[i]);
   return (int)r.v.size();
  }
static long NY(int y,int m,int d,int hh,int mm){return FPDaysFromCivil(y,m,d)*86400+hh*3600+mm*60;}
// The chart's oldest candle (0: none known): rayed price points reach back to it.
static datetime g_first_bar=0;
// The chart's own candles, newest first (shift 0), when a test sets them; else only the first one.
static std::vector<MqlRates> g_chart;
int iBars(const string&,ENUM_TIMEFRAMES){if(!g_chart.empty())return (int)g_chart.size();return g_first_bar>0?1000:0;}
datetime iTime(const string&,ENUM_TIMEFRAMES,int shift)
  {if(!g_chart.empty())return shift>=0 && shift<(int)g_chart.size()?g_chart[shift].time:0;return (g_first_bar>0 && shift==999)?g_first_bar:0;}
int iBarShift(const string&,ENUM_TIMEFRAMES,datetime t,bool){for(int k=0;k<(int)g_chart.size();k++)if(g_chart[k].time<=t)return k;return -1;}
static double ChartBar(int k,int f){if(k<0 || k>=(int)g_chart.size())return 0;const MqlRates& r=g_chart[k];return f==0?r.open:(f==1?r.high:(f==2?r.low:r.close));}
double iOpen(const string&,ENUM_TIMEFRAMES,int k){return ChartBar(k,0);}double iHigh(const string&,ENUM_TIMEFRAMES,int k){return ChartBar(k,1);}
double iLow(const string&,ENUM_TIMEFRAMES,int k){return ChartBar(k,2);}double iClose(const string&,ENUM_TIMEFRAMES,int k){return ChartBar(k,3);}
static int FindZone(FPZoneConfig& c,const string& name){for(int i=0;i<c.count;i++)if(c.zones[i].name==name)return i;return -1;}
static int MarkOfZone(int z){for(int k=0;k<g_zmark_n;k++)if(g_zocc[g_zvis[g_zmark[k].vis].occ].zone==z)return k;return -1;}
static void MakeFib(FPSetup &s,const int uid,const string name,const bool hline,const ENUM_TIMEFRAMES tf)
  {
   s.uid=uid;s.name=name;s.description="";s.hline=hline;s.source_tf=tf;s.visible_mask=FP_ALL_TF_MASK;s.visibility_mode=0;
   s.ta=60000;s.tb=120000;s.pa=1.2;s.pb=1.1;s.left=60000;s.right=120000;s.ray_left=false;s.ray_right=false;
   s.diagonal=true;s.labels=true;s.label_v=0;s.label_h=0;s.label_float=true;s.anchors_locked=false;s.base_color=clrRed;
   s.fill=false;s.opacity=12;s.count=3;double r[]={0,.5,1};
   for(int i=0;i<3;i++){s.levels[i].enabled=true;s.levels[i].value=r[i];s.levels[i].description=FP_DEFAULT_TEXT;s.levels[i].style=0;s.levels[i].width=1;s.levels[i].ink=clrBlue;}
  }
// Synthetic M1 bars: a gentle wave plus a spike at a known minute.
static void MakeBars(long from_server,long to_server)
  {
   g_bars.clear();
   for(long t=from_server;t<=to_server;t+=60)
     {
      MqlRates r{};r.time=t;double base=1.1000+0.0020*std::sin(t/7200.0);
      r.open=base;r.close=base+0.00005;r.high=base+0.00010;r.low=base-0.00010;g_bars.push_back(r);
     }
  }

// ---- price points (1.67): a broker on New York + 7 h, flat at 1.1000 with known candles
static datetime SV(int y,int m,int d,int hh,int mm){return (datetime)FPNYToServer(NY(y,m,d,hh,mm),1,2);}
static int FindRow(FPPointConfig& c,const string& n){for(int i=0;i<c.count;i++)if(c.rows[i].name==n)return i;return -1;}
static int OccOf(int row,long key){for(int i=0;i<g_pocc_n;i++)if(g_pocc[i].row==row && g_pocc[i].key==key)return i;return -1;}
static int OccCount(int row){int n=0;for(int i=0;i<g_pocc_n;i++)if(g_pocc[i].row==row)n++;return n;}
static int LineOf(int occ,int part){for(int k=0;k<g_ppline_n;k++)if(g_ppline[k].occ==occ && g_ppline[k].part==part)return k;return -1;}
static int LabelWith(const string& t){for(int k=0;k<g_pplabel_n;k++)if(g_pplabel[k].w>0 && g_pplabel[k].text.find(t)!=string::npos)return k;return -1;}
static bool PPHasLine(const std::vector<string>& v,const string& t){for(auto& s:v)if(s==t)return true;return false;}
static void PPSetBar(int y,int m,int d,int hh,int mm,double o,double h,double l,double c)
  {
   datetime t=SV(y,m,d,hh,mm);
   for(auto& b:g_bars)if(b.time==t){b.open=o;b.high=h;b.low=l;b.close=c;return;}
   if(!g_bars.empty() && t<=g_bars.back().time){std::printf("no bar at %d.%d %02d:%02d\n",m,d,hh,mm);fails++;}
  }
// Every minute from Friday 13 Nov 2026 09:00 New York to `to`, without the weekend and the daily 17:00-18:00 break.
static void PPMakeBars(datetime to)
  {
   g_bars.clear();
   for(long ny=NY(2026,11,13,9,0);;ny+=60)
     {
      datetime t=(datetime)FPNYToServer(ny,1,2);
      if(t>to)break;
      long day=FPFloorDiv(ny,86400);int dow=FPDow(day),mins=(int)((ny-day*86400)/60);
      bool weekend=(dow==5 && mins>=1020) || dow==6 || (dow==0 && mins<1080);
      if(weekend || (mins>=1020 && mins<1080))continue;
      MqlRates r{};r.time=t;r.open=1.1;r.close=1.1;r.high=1.1001;r.low=1.0999;g_bars.push_back(r);
     }
   PPSetBar(2026,11,15,18,0,1.0990,1.0992,1.0988,1.0991);   // Sunday's open: a gap down from Friday's 1.1000 (NWOG)
   PPSetBar(2026,11,15,18,1,1.0991,1.1000,1.0991,1.1000);   // filled at once
   PPSetBar(2026,11,16,10,23,1.1,1.1030,1.0999,1.1);        // Monday's high
   PPSetBar(2026,11,16,18,0,1.1010,1.1012,1.1008,1.1009);   // Monday evening's reopen: a gap up (Tuesday's NDOG)
   PPSetBar(2026,11,16,18,1,1.1009,1.1009,1.1004,1.1004);   // through its CE
   PPSetBar(2026,11,16,18,2,1.1004,1.1004,1.0999,1.1);      // filled
   PPSetBar(2026,11,17,5,12,1.1,1.1050,1.0999,1.1);         // London's high
   PPSetBar(2026,11,17,9,30,1.1020,1.1022,1.1018,1.1019);   // the 09:30 open gaps up (ORG) ...
   PPSetBar(2026,11,17,9,31,1.1019,1.1019,1.0999,1.1);      // ... and fills: a bearish FVG from 09:30 to 09:32
   PPSetBar(2026,11,17,9,47,1.1,1.1001,1.0950,1.1);         // London's low
   PPSetBar(2026,11,17,12,30,1.1,1.1050,1.0999,1.1);        // touches London's high: not taken
   PPSetBar(2026,11,17,13,5,1.1,1.1051,1.0999,1.1);         // takes it
   PPSetBar(2026,11,17,13,35,1.1,1.1003,1.0999,1.1);        // a swing high in the PM window
   PPSetBar(2026,11,17,13,33,1.1,1.1002,1.0999,1.1002);     // a close above the flat highs: no break (flat candles are no swings)
   PPSetBar(2026,11,17,13,37,1.1,1.1004,1.0999,1.1);        // a wick above it, no close: no break (a new swing high)
   PPSetBar(2026,11,17,13,39,1.1001,1.1001,1.0998,1.0998);  // the last down candle (the order block) ...
   PPSetBar(2026,11,17,13,40,1.0998,1.1000,1.0998,1.1000);  // ... an up candle ...
   PPSetBar(2026,11,17,13,41,1.1000,1.1006,1.0999,1.1005);  // ... and a close above the swing: the break
  }
static void PPScanAll(datetime now){for(int pass=0;pass<20;pass++)for(int i=0;i<g_pocc_n;i++)PPScan(g_pocc[i],g_pact.rows[g_pocc[i].row].kind,now);}

// A price points file as 1.67 wrote it (schema 1), with extra settings flags.
// A settings file as 1.67 (schema 1), 1.68 (schema 2) or 1.69 to 1.71 (schema 3) wrote it.
static void WritePointsV1(const string& name,FPPointConfig& c,int extra_flags,int schema=1)
  {
   int f=FileOpen(name,FILE_WRITE|FILE_BIN,'\t',0);
   FileWriteInteger(f,FPP_MAGIC,4);FileWriteInteger(f,schema,4);
   int flags=(c.enabled?1:0)|(c.end_taken?2:0)|(c.merge?4:0)|(c.pin_left?8:0)|(c.offscreen?16:0)|(c.hover?32:0)|(c.fill?64:0)
             |(c.range_fill?128:0)|(c.alert_sound?256:0)|(c.alert_push?512:0)|extra_flags;
   FileWriteInteger(f,flags,4);
   for(int g=0;g<(schema>=4?10:6);g++)FileWriteInteger(f,(c.group_on[g]?1:0)|(c.group_tf[g]<<1),4);   // six groups to 1.71, ten in 1.71.01
   FileWriteInteger(f,c.days_back,4);FileWriteInteger(f,c.weeks_back,4);FileWriteInteger(f,c.months_back,4);
   FileWriteInteger(f,c.taken_show,4);FileWriteInteger(f,c.week_open,4);FileWriteInteger(f,c.label_mode,4);FileWriteInteger(f,c.label_size,4);
   FileWriteInteger(f,c.opacity,4);FileWriteInteger(f,c.tint,4);
   if(schema>=2)FileWriteInteger(f,c.taken_end,4);
   if(schema>=4){FileWriteInteger(f,c.taken_by,4);FileWriteInteger(f,c.ngroups,4);for(int g=6;g<10;g++)WText(f,c.gname[g]);}
   FileWriteInteger(f,c.count,4);
   for(int i=0;i<c.count;i++)
     {
      WText(f,c.rows[i].name);WText(f,c.rows[i].hname);WText(f,c.rows[i].lname);
      if(schema>=3)WText(f,c.rows[i].sname);   // 1.69 to 1.71
      int v[]={c.rows[i].kind,c.rows[i].sub,c.rows[i].group,c.rows[i].start,c.rows[i].end,c.rows[i].len,c.rows[i].swing,c.rows[i].look,c.rows[i].parts,
               c.rows[i].style,c.rows[i].width,(int)c.rows[i].ink,c.rows[i].label,c.rows[i].ends,c.rows[i].sample,(int)c.rows[i].uid};
      for(int k=0;k<16;k++){if(k==15 && schema>=2)FileWriteInteger(f,c.rows[i].bold,4);FileWriteInteger(f,v[k],4);}
      FileWriteInteger(f,(c.rows[i].enabled?1:0)|(c.rows[i].ray?2:0)|(c.rows[i].alert?4:0)|(schema>=4 && c.rows[i].counts?8:0),4);
     }
   FileWriteInteger(f,FPP_END,4);FileClose(f);
  }

// ---- line stats (1.72): the approved prototype's sample (M15 candles with M1 underneath, made by
// the same seeded steps), and its engine's results on it, to compare with the indicator's rules.
struct LSC{long t;double open,high,low,close;};
struct LSRng{long long seed;double operator()(){seed=seed*16807%2147483647;return (double)(seed-1)/2147483646;}};
static std::vector<LSC> LSSample15()
  {
   LSRng rnd{7};const double PJ=0.0001;
   double W[][2]={{0,1.08440},{2,1.08470},{7,1.08410},{12,1.08380},{17,1.08486},{19,1.08466},{24,1.08330},{28,1.08362},{33,1.08300},{41,1.08440},{45,1.08486},{47,1.08462},{53,1.08380},{58,1.08470},{59,1.08524},{60,1.08476},{62,1.08452},{63,1.08470},{64,1.08486},{65,1.08562},{66,1.08600},{67,1.08630},{78,1.08700},{84,1.08640},{89,1.08540},{90,1.08524},{92,1.08540},{98,1.08742},{102,1.08640},{105,1.08560},{106,1.08528},{108,1.08545},{112,1.08610},{116,1.08540},{117,1.08514},{118,1.08494},{119,1.08472},{120,1.08532},{123,1.08560},{130,1.08690},{136,1.08610},{138,1.08532},{140,1.08600},{143,1.08650}};
   int nw=sizeof(W)/sizeof(W[0]),n=144;
   std::vector<double> closes;
   for(int i=0;i<n;i++)
     {
      int k=0;while(k<nw-2 && W[k+1][0]<i)k++;
      double a=W[k][0],pa=W[k][1],b=W[k+1][0],pb=W[k+1][1],t=b==a?0:std::min(1.0,(i-a)/(b-a));
      closes.push_back(pa+(pb-pa)*t+(rnd()-0.5)*0.8*PJ);
     }
   std::vector<long> times;long m=15*60;while((int)times.size()<n){if(!(m%1440>=1020 && m%1440<1080))times.push_back(m);m+=15;}
   std::vector<LSC> cs;double prev=1.08430;
   for(int i=0;i<n;i++){double o=prev,c=closes[i];double hi=std::max(o,c)+rnd()*1.1*PJ;double lo=std::min(o,c)-rnd()*1.1*PJ;cs.push_back({times[i],o,hi,lo,c});prev=c;}
   const double X=NAN;
   auto set=[&](int i,double o,double h,double l,double c){if(!std::isnan(o))cs[i].open=o;if(!std::isnan(h))cs[i].high=h;if(!std::isnan(l))cs[i].low=l;if(!std::isnan(c)){cs[i].close=c;if(i+1<n)cs[i+1].open=c;}};
   set(2,X,1.08500,X,1.08470);
   for(int i=3;i<8;i++)cs[i].high=std::min(cs[i].high,1.08470);
   for(int i=8;i<17;i++)cs[i].high=std::min(cs[i].high,1.08484);
   set(17,X,1.08504,X,1.08486);set(18,X,1.08489,X,1.08474);set(45,X,1.08493,X,1.08486);set(46,X,1.08542,1.08462,1.08468);
   set(58,X,1.08484,X,1.08478);set(59,X,1.08531,1.08474,1.08524);set(60,X,1.08529,1.08468,1.08474);
   set(61,X,1.08478,X,1.08458);set(62,X,X,1.08446,1.08452);set(63,X,1.08476,X,1.08470);set(64,X,1.08494,1.08466,1.08486);
   set(65,X,1.08571,1.08482,1.08562);set(66,X,1.08612,1.08548,1.08600);set(67,X,1.08640,1.08590,1.08630);
   set(89,X,X,1.08528,1.08536);set(90,X,X,1.08494,1.08524);set(91,X,X,1.08518,X);set(105,X,X,1.08548,1.08556);set(106,X,X,1.08468,1.08528);
   set(107,X,X,1.08522,X);set(116,X,X,1.08524,1.08530);set(117,X,X,1.08506,1.08514);set(118,X,1.08516,1.08488,1.08494);
   set(119,X,1.08498,1.08462,1.08472);set(120,X,1.08540,1.08466,1.08532);set(121,X,X,1.08526,X);
   set(137,X,X,1.08548,X);set(138,X,X,1.08524,1.08540);set(139,X,X,1.08534,X);
   for(int i=1;i<n;i++){LSC& b=cs[i];b.high=std::max(b.high,std::max(b.open,b.close));b.low=std::min(b.low,std::min(b.open,b.close));}
   return cs;
  }
static std::vector<LSC> LSToM1(const std::vector<LSC>& cs15)
  {
   LSRng rnd{11};std::vector<LSC> m1;
   for(const LSC& b:cs15)
     {
      bool up=b.close>=b.open;bool hiFirst=up?rnd()<0.25:rnd()<0.75;
      int a=1+(int)std::floor(rnd()*12);int c=a+1+(int)std::floor(rnd()*(13-a));
      double e1=hiFirst?b.high:b.low,e2=hiFirst?b.low:b.high,span=b.high-b.low;
      double px[4]={0,a+0.5,c+0.5,15},py[4]={b.open,e1,e2,b.close};
      auto at=[&](double x){for(int k=0;k<3;k++){if(x<=px[k+1])return py[k]+(py[k+1]-py[k])*(x-px[k])/(px[k+1]-px[k]);}return b.close;};
      double prev=b.open;
      for(int k=0;k<15;k++)
        {
         double cl=k==14?b.close:at(k+1)+(rnd()-0.5)*0.25*span;
         cl=std::min(b.high,std::max(b.low,cl));
         double h=std::min(b.high,std::max(prev,cl)+rnd()*0.1*span);double l=std::max(b.low,std::min(prev,cl)-rnd()*0.1*span);
         if(k==(hiFirst?a:c))h=b.high;
         if(k==(hiFirst?c:a))l=b.low;
         m1.push_back({b.t+k,prev,h,l,cl});prev=cl;
        }
     }
   return m1;
  }
static long LS_MON=0;   // Monday 16 Nov 2026 00:00 New York: the sample's minute 0
static long LSSrv(long jsmin){return FPNYToServer(LS_MON+jsmin*60,1,2);}
static long LSJs(datetime t){return (FPServerToNY((long)t,1,2)-LS_MON)/60;}
// The sample's minutes as the chart's M1 bars (broker on New York + 7 h).
static void LSSampleBars()
  {
   LS_MON=NY(2026,11,16,0,0);
   std::vector<LSC> m1=LSToM1(LSSample15());
   g_bars.clear();
   for(const LSC& b:m1){MqlRates r{};r.time=LSSrv(b.t);r.open=b.open;r.high=b.high;r.low=b.low;r.close=b.close;g_bars.push_back(r);}
  }
static std::string LSF2(double v){char b[64];std::snprintf(b,sizeof b,"%.2f",v);return b;}
static std::string LSF5(double v){char b[64];std::snprintf(b,sizeof b,"%.5f",v);return b;}
// The prototype's dump format (stats/dump.js) of slots M1, M5, M15, H1, H4 read from the origin minute.
static std::string LSDump(FPLSConfig& c)
  {
   const char* names[]={"M1","M5","M15","H1","H4"};ENUM_TIMEFRAMES tfs[]={PERIOD_M1,PERIOD_M5,PERIOD_M15,PERIOD_H1,PERIOD_H4};
   static FPLSSlot S[5];
   const char* outs[]={"open","R","T"};const char* kinds[]={"touch","sweep","reversed"};const char* gaps[]={"FVG","UFVG","VI","SPB","IFVG","BPR","Opening gap"};
   std::string o;char b[512];
   long origin=0;for(auto& r:g_bars)if(r.high==1.08500){origin=r.time;break;}
   for(int k=0;k<5;k++)
     {
      FPLSSlot& s=S[k];
      int n=LSLoad(s,tfs[k],(datetime)(LSSrv(0)-86400),(datetime)(LSSrv(0)+4*86400),(datetime)(LSSrv(0)+4*86400));
      s.o=LSLocate(s.r,n,(datetime)origin);
      LSBands(s,c,LSPip());LSAnalyse(s,1.085,1.085,LSPip(),c,true);
      std::snprintf(b,sizeof b,"== %s n %d o %ld armed %d side0 %d tests %d\n",names[k],n,LSJs(s.r[s.o].time),s.armed,s.side0,s.ntest);o+=b;
      for(int q=0;q<s.ntest;q++)
        {
         FPLSTest& t=s.t[q];
         std::string dir=t.dir==0?"-":(t.dir>0?"bull":"bear");
         std::snprintf(b,sizeof b,"#%d %ld..%ld from %d %s %s ses %d bars %d touches %d",q+1,LSJs(s.r[t.start].time),LSJs(s.r[t.end].time),t.from,
                       outs[t.out],t.out==0?"-":dir.c_str(),t.session,t.bars,t.touches);o+=b;
         if(t.out==FPLS_HELD)
           {
            std::string mss=t.mss_at>=0?std::to_string(LSJs(s.r[t.mss_at].time))+"@"+LSF5(t.mss_level):"-";
            std::snprintf(b,sizeof b," kind %s depth %s react %s/%d back %d rm %s mss %s",kinds[t.kind],LSF2(t.depth).c_str(),LSF2(t.react).c_str(),t.peak_bars,t.back_bars,LSF2(t.rmult).c_str(),mss.c_str());o+=b;
            if(t.tt>=0){std::snprintf(b,sizeof b," rev %ld %s %s",LSJs(s.r[t.tt].time),LSF2(t.tt_by).c_str(),LSF2(t.back_by).c_str());o+=b;}
           }
         if(t.out==FPLS_BROKE)
           {
            std::string fl=t.failed?std::to_string(LSJs(s.r[t.fail_at].time)):"-";
            std::snprintf(b,sizeof b," disp %d closeBy %s failed %s follow %s/%d next %s",t.disp?1:0,LSF2(t.close_by).c_str(),fl.c_str(),LSF2(t.follow).c_str(),t.follow_bars,t.next<0?"-":outs[t.next]);o+=b;
           }
         o+="\n";
        }
      for(int q=0;q<s.ngap;q++){std::snprintf(b,sizeof b,"  gap %s %s %ld %ld %s %s\n",gaps[s.g[q].type],s.g[q].dir>0?"bull":"bear",LSJs(s.r[s.g[q].i0].time),LSJs(s.r[s.g[q].i1].time),LSF5(s.g[q].lo).c_str(),LSF5(s.g[q].hi).c_str());o+=b;}
      for(int q=0;q<s.nnear;q++){std::snprintf(b,sizeof b,"  near %s %ld %s %s\n",s.nm[q].dir>0?"bull":"bear",LSJs(s.r[s.nm[q].i].time),LSF2(s.nm[q].gap).c_str(),LSF2(s.nm[q].react).c_str());o+=b;}
      for(int q=0;q<s.nrole;q++){std::snprintf(b,sizeof b,"  role %s %ld %ld %d\n",s.role[q].role>0?"support":"resistance",LSJs(s.r[s.role[q].i0].time),LSJs(s.r[s.role[q].i1].time),s.role[q].t1-s.role[q].t0);o+=b;}
     }
   auto V=[&](int v){return v==1?"agree":(v==-1?"negate":(v==0?"pending":"na"));};
   int vl[][2]={{0,2},{2,4},{2,3},{1,3}};
   for(auto& p:vl){std::string x;FPLSSlot& lo=S[p[0]];for(int q=0;q<lo.ntest;q++){if(lo.t[q].out==0)continue;if(!x.empty())x+=",";x+=V(LSVerdict(lo,q,S[p[1]]));}o+=std::string("verdict ")+names[p[0]]+">"+names[p[1]]+" "+x+"\n";}
   int il[][2]={{2,0},{3,2}};
   for(auto& p:il){std::string x;FPLSSlot& hi=S[p[0]];for(int q=0;q<hi.ntest;q++){if(hi.t[q].out==0)continue;if(!x.empty())x+=",";x+=V(LSInside(hi,q,S[p[1]]));}o+=std::string("inside ")+names[p[0]]+"<"+names[p[1]]+" "+x+"\n";}
   return o;
  }
// A slot of hand-made M15 candles {open, high, low, close}, from server time t0.
static void LSMake(FPLSSlot& s,const std::vector<std::array<double,4>>& ohlc,FPLSConfig& c,long t0=1700000100)
  {
   s.r.v.clear();
   for(size_t i=0;i<ohlc.size();i++){MqlRates r{};r.time=(datetime)(t0+(long)i*900);r.open=ohlc[i][0];r.high=ohlc[i][1];r.low=ohlc[i][2];r.close=ohlc[i][3];s.r.v.push_back(r);}
   s.tf=PERIOD_M15;s.last=(int)s.r.v.size();s.o=0;
   LSBands(s,c,LSPip());
  }
static bool LSNear(double a,double b,double tol=1e-6){return std::fabs(a-b)<=tol;}
// The prototype engine's results on its sample (stats/dump.js), pips mode and ATR mode.
static const char* LS_PROTO_PIPS=R"LS(== M1 n 2160 o 939 armed 44 side0 -1 tests 16
#1 1227..1242 from -1 R bear ses 0 bars 16 touches 3 kind touch depth 0.40 react 4.00/6 back 399 rm 2.86 mss -
#2 1641..1656 from -1 T bull ses 1 bars 16 touches 14 disp 1 closeBy 3.77 failed 1661 follow 4.20/2 next T
#3 1659..1661 from 1 T bear ses 1 bars 3 touches 2 disp 1 closeBy 3.80 failed - follow 3.80/0 next T
#4 1853..1854 from -1 T bull ses 1 bars 2 touches 2 disp 1 closeBy 3.10 failed - follow 3.10/0 next T
#5 1861..1864 from 1 T bear ses 1 bars 4 touches 3 disp 0 closeBy 2.95 failed 1866 follow 3.20/0 next T
#6 1866..1866 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 2.11 failed - follow 2.90/1 next T
#7 1869..1874 from 1 T bear ses 1 bars 6 touches 5 disp 0 closeBy 2.60 failed - follow 3.75/12 next R
#8 1928..1933 from -1 R bear ses 2 bars 6 touches 4 kind touch depth -0.60 react 3.40/0 back 5 rm 3.40 mss 1933@1.08479
#9 1938..1946 from -1 T bull ses 2 bars 9 touches 5 disp 1 closeBy 2.82 failed - follow 7.10/1 next R
#10 2315..2322 from 1 R bull ses 2 bars 8 touches 7 kind touch depth 0.60 react 4.82/1 back 236 rm 3.01 mss 2323@1.08542
#11 2618..2621 from 1 T bear ses 0 bars 4 touches 4 disp 1 closeBy 3.09 failed 2624 follow 3.20/0 next T
#12 2623..2624 from -1 T bull ses 0 bars 2 touches 2 disp 1 closeBy 2.80 failed - follow 4.31/4 next R
#13 2783..2787 from 1 R bull ses 0 bars 5 touches 5 kind touch depth -0.60 react 3.78/1 back 13 rm 3.78 mss 2788@1.08524
#14 2800..2808 from 1 T bear ses 0 bars 9 touches 9 disp 1 closeBy 2.03 failed - follow 3.80/8 next R
#15 2817..2819 from -1 R bear ses 0 bars 3 touches 3 kind touch depth -0.20 react 3.40/3 back 13 rm 3.40 mss -
#16 2832..2833 from -1 T bull ses 0 bars 2 touches 2 disp 1 closeBy 3.62 failed - follow 4.99/8 next -
  gap FVG bull 1650 1652 1.08499 1.08500
  gap FVG bull 1852 1854 1.08485 1.08508
  gap FVG bear 1861 1863 1.08499 1.08500
  gap FVG bull 1865 1867 1.08485 1.08515
  gap FVG bull 1945 1947 1.08485 1.08521
  gap FVG bull 2320 2322 1.08499 1.08511
  gap FVG bear 2801 2803 1.08495 1.08500
  gap FVG bull 2831 2833 1.08481 1.08508
  gap IFVG bear 1659 1659 1.08499 1.08500
  gap IFVG bear 1863 1863 1.08485 1.08508
  gap IFVG bull 1866 1866 1.08499 1.08500
  gap IFVG bear 1873 1873 1.08485 1.08515
  gap IFVG bear 2621 2621 1.08485 1.08521
  gap IFVG bear 2619 2619 1.08499 1.08511
  gap IFVG bull 2832 2832 1.08495 1.08500
  gap BPR bear 1852 1863 1.08499 1.08500
  gap BPR bull 1861 1867 1.08499 1.08500
  gap BPR bull 2801 2833 1.08495 1.08500
  role resistance 939 1656 2
  role support 1656 1661 1
  role resistance 1661 1854 1
  role support 1854 1864 1
  role resistance 1864 1866 1
  role support 1866 1874 1
  role resistance 1874 1946 2
  role support 1946 2621 2
  role resistance 2621 2624 1
  role support 2624 2808 2
  role resistance 2808 2833 2
  role support 2833 3179 0
== M5 n 432 o 935 armed 9 side0 -1 tests 11
#1 1225..1240 from -1 R bear ses 0 bars 4 touches 1 kind touch depth 0.40 react 11.89/11 back 80 rm 8.49 mss 1280@1.08435
#2 1640..1660 from -1 R bear ses 1 bars 5 touches 5 kind sweep depth 4.20 react 8.54/11 back 38 rm 1.64 mss 1695@1.08450
#3 1850..1850 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 3.10 failed 1860 follow 3.10/0 next T
#4 1860..1860 from 1 T bear ses 1 bars 1 touches 1 disp 1 closeBy 2.95 failed - follow 5.40/9 next R
#5 1865..1870 from -1 R bear ses 1 bars 2 touches 2 kind sweep depth 2.90 react 5.40/7 back 11 rm 1.39 mss -
#6 1925..1945 from -1 T bull ses 2 bars 5 touches 5 disp 1 closeBy 6.20 failed - follow 14.66/12 next R
#7 2315..2320 from 1 R bull ses 2 bars 2 touches 2 kind touch depth 0.60 react 11.27/11 back 47 rm 7.04 mss 2405@1.08662
#8 2615..2620 from 1 R bull ses 0 bars 2 touches 2 kind sweep depth 3.20 react 8.81/11 back 32 rm 2.10 mss 2690@1.08593
#9 2780..2810 from 1 T bear ses 0 bars 7 touches 4 disp 0 closeBy 3.06 failed 2830 follow 3.80/1 next R
#10 2815..2815 from -1 R bear ses 0 bars 1 touches 1 kind touch depth -0.20 react 3.80/0 back 3 rm 3.80 mss 2815@1.08506
#11 2830..2830 from -1 T bull ses 0 bars 1 touches 1 disp 1 closeBy 3.20 failed - follow 7.67/11 next -
  gap FVG bull 1845 1855 1.08488 1.08517
  gap FVG bull 1940 1950 1.08495 1.08552
  gap FVG bear 2795 2805 1.08498 1.08512
  gap FVG bull 2825 2835 1.08477 1.08526
  gap IFVG bear 1860 1860 1.08488 1.08517
  gap IFVG bear 2315 2315 1.08495 1.08552
  gap IFVG bull 2830 2830 1.08498 1.08512
  gap BPR bull 2795 2835 1.08498 1.08512
  near bear 1260 1.81 14.87
  near bull 2335 1.75 14.80
  near bull 2650 2.32 12.11
  near bull 3100 1.40 14.60
  role resistance 935 1850 3
  role support 1850 1860 1
  role resistance 1860 1945 2
  role support 1945 2810 3
  role resistance 2810 2830 2
  role support 2830 3175 0
== M15 n 144 o 930 armed 3 side0 -1 tests 7
#1 1215..1230 from -1 R bear ses 0 bars 2 touches 1 kind touch depth 0.40 react 17.46/6 back 27 rm 12.47 mss 1305@1.08373
#2 1635..1650 from -1 R bear ses 1 bars 2 touches 2 kind sweep depth 4.20 react 11.76/8 back 13 rm 2.26 mss -
#3 1845..1860 from -1 R bear ses 1 bars 2 touches 2 kind reversed depth 3.10 react 5.40/3 back 4 rm 1.32 mss - rev 1845 2.40 2.60
#4 1920..1935 from -1 T bull ses 2 bars 2 touches 2 disp 1 closeBy 6.20 failed - follow 20.20/12 next R
#5 2310..2310 from 1 R bull ses 2 bars 1 touches 1 kind touch depth 0.60 react 25.28/8 back 16 rm 15.80 mss 2400@1.08662
#6 2610..2610 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 12.25/7 back 11 rm 2.92 mss -
#7 2775..2820 from 1 R bull ses 0 bars 4 touches 4 kind reversed depth 3.80 react 19.61/10 back -1 rm 4.09 mss 2925@1.08622 rev 2805 2.80 3.20
  gap FVG bull 1920 1950 1.08494 1.08548
  gap FVG bear 2775 2805 1.08498 1.08506
  gap FVG bull 2805 2835 1.08498 1.08526
  gap IFVG bear 2805 2805 1.08494 1.08548
  gap IFVG bull 2820 2820 1.08498 1.08506
  gap BPR bull 2775 2835 1.08498 1.08506
  near bull 3090 1.40 15.47
  role resistance 930 1935 4
  role support 1935 3165 3
== H1 n 36 o 900 armed 1 side0 -1 tests 7
#1 1200..1200 from -1 R bear ses 0 bars 1 touches 1 kind touch depth 0.40 react 20.28/4 back 7 rm 14.49 mss -
#2 1620..1620 from -1 R bear ses 1 bars 1 touches 1 kind sweep depth 4.20 react 11.76/2 back 3 rm 2.26 mss -
#3 1800..1860 from -1 R bear ses 1 bars 2 touches 2 kind reversed depth 3.10 react 5.40/0 back 1 rm 1.32 mss - rev 1800 2.40 3.00
#4 1920..1920 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 13.00 failed - follow 25.28/8 next R
#5 2280..2280 from 1 R bull ses 2 bars 1 touches 1 kind touch depth 0.60 react 25.28/2 back 4 rm 15.80 mss 2400@1.08708
#6 2580..2580 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 12.25/2 back 3 rm 2.92 mss -
#7 2760..2820 from 1 R bull ses 0 bars 2 touches 2 kind reversed depth 3.80 react 19.61/2 back -1 rm 4.09 mss - rev 2760 2.80 6.32
  near bull 3060 1.40 15.47
  role resistance 900 1920 4
  role support 1920 3120 3
== H4 n 10 o 780 armed 1 side0 -1 tests 6
#1 1020..1020 from -1 R bear ses 0 bars 1 touches 1 kind touch depth 0.40 react 20.28/1 back 2 rm 14.49 mss -
#2 1500..1500 from -1 R bear ses 0 bars 1 touches 1 kind sweep depth 4.20 react 17.70/0 back 1 rm 3.40 mss -
#3 1740..1740 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 13.00 failed - follow 25.28/2 next R
#4 2220..2220 from 1 R bull ses 2 bars 1 touches 1 kind touch depth 0.60 react 25.28/0 back 1 rm 15.80 mss 2220@1.08504
#5 2460..2460 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 22.03/0 back 1 rm 5.24 mss 2460@1.08504
#6 2700..2700 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.80 react 19.61/1 back -1 rm 4.09 mss -
  role resistance 780 1740 3
  role support 1740 2940 3
verdict M1>M15 agree,negate,negate,negate,negate,negate,negate,negate,agree,agree,negate,negate,agree,negate,negate,negate
verdict M15>H4 agree,agree,negate,agree,agree,agree,agree
verdict M15>H1 agree,agree,agree,agree,agree,agree,agree
verdict M5>H1 agree,agree,negate,negate,agree,agree,agree,agree,negate,negate,negate
inside M15<M1 agree,negate,negate,agree,agree,negate,agree
inside H1<M15 agree,agree,agree,agree,agree,agree,agree
)LS";
static const char* LS_PROTO_ATR=R"LS(== M1 n 2160 o 939 armed 40 side0 -1 tests 22
#1 940..940 from -1 R bear ses 2 bars 1 touches 1 kind touch depth -0.05 react 4.68/12 back 228 rm 47.50 mss -
#2 1228..1229 from -1 R bear ses 0 bars 2 touches 2 kind sweep depth 0.40 react 2.01/12 back 422 rm 4.09 mss 1248@1.08464
#3 1651..1652 from -1 T bull ses 1 bars 2 touches 2 disp 1 closeBy 1.16 failed - follow 4.20/6 next T
#4 1659..1659 from 1 T bear ses 1 bars 1 touches 1 disp 1 closeBy 0.34 failed - follow 3.80/2 next R
#5 1660..1660 from -1 R bear ses 1 bars 1 touches 1 kind sweep depth 0.36 react 3.80/1 back 193 rm 7.92 mss 1660@1.08505
#6 1853..1853 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 1.25 failed - follow 3.10/1 next R
#7 1861..1861 from 1 R bull ses 1 bars 1 touches 1 kind touch depth -0.04 react 2.13/0 back 1 rm 17.65 mss 1861@1.08486
#8 1862..1862 from 1 T bear ses 1 bars 1 touches 1 disp 0 closeBy 0.56 failed 1866 follow 3.20/2 next R
#9 1863..1863 from -1 R bear ses 1 bars 1 touches 1 kind touch depth -0.10 react 3.20/1 back 3 rm 24.19 mss 1863@1.08517
#10 1866..1866 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 2.11 failed 1870 follow 2.90/1 next T
#11 1870..1870 from 1 T bear ses 1 bars 1 touches 1 disp 0 closeBy 0.42 failed - follow 3.36/12 next R
#12 1871..1872 from -1 R bear ses 1 bars 2 touches 2 kind touch depth 0.09 react 3.43/12 back 74 rm 14.64 mss 1872@1.08517
#13 1946..1946 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 2.82 failed - follow 7.10/1 next T
#14 2318..2318 from 1 T bear ses 2 bars 1 touches 1 disp 1 closeBy 0.21 failed 2321 follow 0.60/1 next R
#15 2319..2319 from -1 R bear ses 2 bars 1 touches 1 kind touch depth 0.01 react 0.60/0 back 2 rm 5.24 mss 2319@1.08501
#16 2321..2321 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 1.59 failed - follow 4.82/2 next R
#17 2618..2618 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 0.15 react 2.07/0 back 1 rm 7.29 mss -
#18 2619..2619 from 1 T bear ses 0 bars 1 touches 1 disp 1 closeBy 1.01 failed 2624 follow 3.20/2 next R
#19 2621..2621 from -1 R bear ses 0 bars 1 touches 1 kind sweep depth 0.23 react 3.20/0 back 2 rm 8.72 mss 2621@1.08523
#20 2623..2624 from -1 T bull ses 0 bars 2 touches 2 disp 1 closeBy 2.80 failed - follow 4.31/4 next T
#21 2801..2802 from 1 T bear ses 0 bars 2 touches 2 disp 1 closeBy 1.06 failed - follow 3.55/11 next T
#22 2832..2832 from -1 T bull ses 0 bars 1 touches 1 disp 1 closeBy 1.48 failed - follow 4.99/9 next -
  gap FVG bull 1650 1652 1.08499 1.08500
  gap FVG bull 1852 1854 1.08485 1.08508
  gap FVG bear 1861 1863 1.08499 1.08500
  gap FVG bull 1865 1867 1.08485 1.08515
  gap FVG bull 1945 1947 1.08485 1.08521
  gap FVG bull 2320 2322 1.08499 1.08511
  gap FVG bear 2801 2803 1.08495 1.08500
  gap FVG bull 2831 2833 1.08481 1.08508
  gap IFVG bear 1659 1659 1.08499 1.08500
  gap IFVG bear 1863 1863 1.08485 1.08508
  gap IFVG bull 1866 1866 1.08499 1.08500
  gap IFVG bear 1873 1873 1.08485 1.08515
  gap IFVG bear 2621 2621 1.08485 1.08521
  gap IFVG bear 2619 2619 1.08499 1.08511
  gap IFVG bull 2832 2832 1.08495 1.08500
  gap BPR bear 1852 1863 1.08499 1.08500
  gap BPR bull 1861 1867 1.08499 1.08500
  gap BPR bull 2801 2833 1.08495 1.08500
  role resistance 939 1652 3
  role support 1652 1659 1
  role resistance 1659 1853 2
  role support 1853 1862 2
  role resistance 1862 1866 2
  role support 1866 1870 1
  role resistance 1870 1946 2
  role support 1946 2318 1
  role resistance 2318 2321 2
  role support 2321 2619 2
  role resistance 2619 2624 2
  role support 2624 2802 1
  role resistance 2802 2832 1
  role support 2832 3179 0
== M5 n 432 o 935 armed 8 side0 -1 tests 13
#1 940..940 from -1 R bear ses 2 bars 1 touches 1 kind touch depth -0.05 react 8.55/12 back 45 rm 36.97 mss -
#2 1225..1225 from -1 R bear ses 0 bars 1 touches 1 kind sweep depth 0.40 react 8.99/11 back 85 rm 15.72 mss 1280@1.08435
#3 1650..1655 from -1 R bear ses 1 bars 2 touches 2 kind reversed depth 4.20 react 0.46/0 back 1 rm 0.10 mss 1695@1.08450 rev 1650 1.13 0.34
#4 1660..1660 from -1 R bear ses 1 bars 1 touches 1 kind sweep depth 0.36 react 8.54/11 back 38 rm 15.79 mss 1660@1.08480
#5 1850..1850 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 3.10 failed 1860 follow 3.10/0 next R
#6 1860..1865 from 1 R bull ses 1 bars 2 touches 2 kind reversed depth 3.20 react 2.90/0 back 1 rm 0.84 mss 1865@1.08484 rev 1860 2.95 0.75
#7 1870..1870 from 1 T bear ses 1 bars 1 touches 1 disp 1 closeBy 2.60 failed - follow 5.40/7 next R
#8 1935..1935 from -1 R bear ses 2 bars 1 touches 1 kind touch depth -0.11 react 1.80/0 back 2 rm 9.17 mss -
#9 1945..1945 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 6.20 failed - follow 14.66/12 next R
#10 2315..2320 from 1 R bull ses 2 bars 2 touches 2 kind reversed depth 0.60 react 11.27/11 back 47 rm 14.86 mss 2405@1.08662 rev 2315 0.58 2.40
#11 2615..2620 from 1 R bull ses 0 bars 2 touches 2 kind reversed depth 3.20 react 8.81/11 back 36 rm 2.54 mss 2690@1.08593 rev 2615 1.01 2.80
#12 2800..2800 from 1 T bear ses 0 bars 1 touches 1 disp 1 closeBy 0.60 failed 2830 follow 3.80/3 next T
#13 2830..2830 from -1 T bull ses 0 bars 1 touches 1 disp 1 closeBy 3.20 failed - follow 7.67/11 next -
  gap FVG bull 1845 1855 1.08488 1.08517
  gap FVG bull 1940 1950 1.08495 1.08552
  gap FVG bear 2795 2805 1.08498 1.08512
  gap FVG bull 2825 2835 1.08477 1.08526
  gap IFVG bear 1860 1860 1.08488 1.08517
  gap IFVG bear 2315 2315 1.08495 1.08552
  gap IFVG bull 2830 2830 1.08498 1.08512
  gap BPR bull 2795 2835 1.08498 1.08512
  near bear 1260 2.65 14.87
  near bull 2335 2.58 14.80
  near bull 3100 2.24 14.60
  role resistance 935 1850 5
  role support 1850 1870 2
  role resistance 1870 1945 2
  role support 1945 2800 3
  role resistance 2800 2830 1
  role support 2830 3175 0
== M15 n 144 o 930 armed 3 side0 -1 tests 7
#1 1215..1215 from -1 R bear ses 0 bars 1 touches 1 kind sweep depth 0.40 react 17.46/7 back 29 rm 25.88 mss 1305@1.08373
#2 1650..1650 from -1 R bear ses 1 bars 1 touches 1 kind sweep depth 4.20 react 11.76/8 back 13 rm 2.63 mss -
#3 1845..1860 from -1 R bear ses 1 bars 2 touches 2 kind reversed depth 3.10 react 5.40/3 back 5 rm 1.59 mss - rev 1845 2.40 2.60
#4 1935..1935 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 6.20 failed - follow 20.20/12 next R
#5 2310..2310 from 1 R bull ses 2 bars 1 touches 1 kind sweep depth 0.60 react 25.28/8 back 16 rm 29.10 mss 2400@1.08662
#6 2610..2610 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 12.25/7 back 12 rm 3.44 mss -
#7 2790..2820 from 1 R bull ses 0 bars 3 touches 3 kind reversed depth 3.80 react 19.61/10 back -1 rm 4.73 mss 2925@1.08622 rev 2805 2.80 3.20
  gap FVG bull 1920 1950 1.08494 1.08548
  gap FVG bear 2775 2805 1.08498 1.08506
  gap FVG bull 2805 2835 1.08498 1.08526
  gap IFVG bear 2805 2805 1.08494 1.08548
  gap IFVG bull 2820 2820 1.08498 1.08506
  gap BPR bull 2775 2835 1.08498 1.08506
  near bull 3090 2.08 15.47
  role resistance 930 1935 4
  role support 1935 3165 3
== H1 n 36 o 900 armed 1 side0 -1 tests 7
#1 1200..1200 from -1 R bear ses 0 bars 1 touches 1 kind touch depth 0.40 react 20.28/4 back 7 rm 19.25 mss -
#2 1620..1620 from -1 R bear ses 1 bars 1 touches 1 kind sweep depth 4.20 react 11.76/2 back 3 rm 2.42 mss -
#3 1800..1860 from -1 R bear ses 1 bars 2 touches 2 kind reversed depth 3.10 react 5.40/0 back 1 rm 1.43 mss - rev 1800 2.40 3.00
#4 1920..1920 from -1 T bull ses 2 bars 1 touches 1 disp 1 closeBy 13.00 failed - follow 25.28/8 next R
#5 2280..2280 from 1 R bull ses 2 bars 1 touches 1 kind touch depth 0.60 react 25.28/2 back 4 rm 19.60 mss 2400@1.08708
#6 2580..2580 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 12.25/2 back 3 rm 3.07 mss -
#7 2760..2820 from 1 R bull ses 0 bars 2 touches 2 kind reversed depth 3.80 react 19.61/2 back -1 rm 4.22 mss - rev 2760 2.80 6.32
  near bull 3060 1.57 15.47
  role resistance 900 1920 4
  role support 1920 3120 3
== H4 n 10 o 780 armed 1 side0 -1 tests 6
#1 1020..1020 from -1 R bear ses 0 bars 1 touches 1 kind touch depth 0.40 react 20.28/1 back 2 rm 15.05 mss -
#2 1500..1500 from -1 R bear ses 0 bars 1 touches 1 kind sweep depth 4.20 react 17.70/0 back 1 rm 3.20 mss -
#3 1740..1740 from -1 T bull ses 1 bars 1 touches 1 disp 1 closeBy 13.00 failed - follow 25.28/2 next R
#4 2220..2220 from 1 R bull ses 2 bars 1 touches 1 kind touch depth 0.60 react 25.28/0 back 1 rm 11.51 mss 2220@1.08504
#5 2460..2460 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.20 react 22.03/0 back 1 rm 4.46 mss 2460@1.08504
#6 2700..2700 from 1 R bull ses 0 bars 1 touches 1 kind sweep depth 3.80 react 19.61/1 back -1 rm 3.48 mss -
  role resistance 780 1740 3
  role support 1740 2940 3
verdict M1>M15 na,agree,negate,negate,agree,negate,negate,negate,agree,negate,negate,agree,agree,negate,negate,negate,agree,negate,negate,negate,negate,negate
verdict M15>H4 agree,agree,negate,agree,agree,agree,agree
verdict M15>H1 agree,agree,agree,agree,agree,agree,agree
verdict M5>H1 na,agree,agree,agree,negate,negate,negate,negate,agree,agree,agree,negate,negate
inside M15<M1 agree,agree,agree,agree,negate,agree,negate
inside H1<M15 agree,agree,agree,agree,agree,agree,agree
)LS";

int main()
  {
   g_prefix="FP5.Main.abc123.";g_scale=1.0;g_tf=11;g_width=1000;g_height=600;

   // ---- 1.61 behaviour kept
   CHECK(InpMaximumSetups==1000 && FP_MAX_SETUPS==1000 && InpFrameMilliseconds==8);
   CHECK(FPLabelX(-200,300,-200,300,50,1000,0,false,false,true,3)==3);
   CHECK((FPAdaptMask(((long)1<<4)|((long)1<<11),11,14,0)&((long)1<<14))!=0);
   g_count=4;MakeFib(g_sets[0],10,"zeta fib",false,PERIOD_H1);MakeFib(g_sets[1],11,"Alpha line",true,PERIOD_M5);
   MakeFib(g_sets[2],12,"beta",false,PERIOD_D1);MakeFib(g_sets[3],13,"Gamma line",true,PERIOD_H1);
   g_list_sort=1;g_list_desc=false;g_list_key="";ListRebuild();
   CHECK(g_list_n==4 && g_list_idx[0]==1 && g_list_idx[3]==0);
   g_count=0;

   // ---- hotkeys: three distinct shortcuts
   int key=0;bool c=false,s=false,a=false;
   CHECK(ParseHotkey(InpZonesHotkey,key,c,s,a) && key=='K' && c && s && !a);
   g_panel_key='H';g_duplicate_key='D';g_zones_key='K';CHECK(!ShortcutsClash());
   g_zones_key='H';CHECK(ShortcutsClash());g_zones_key='K';

   // ---- calendar and daylight saving
   CHECK(FPDaysFromCivil(1970,1,1)==0 && FPDow(0)==4);
   long d17=FPDaysFromCivil(2026,11,17);CHECK(FPDow(d17)==2);   // Tuesday
   {int y=0,m=0,d=0;FPCivilFromDays(d17,y,m,d);CHECK(y==2026 && m==11 && d==17);}
   {bool ok=true;for(long z=-800;z<30000;z+=37){int y=0,m=0,d=0;FPCivilFromDays(z,y,m,d);ok=ok && FPDaysFromCivil(y,m,d)==z;}CHECK(ok);}
   CHECK(FPNthSunday(2026,3,2)==8 && FPNthSunday(2026,11,1)==1 && FPLastSunday(2026,3)==29 && FPLastSunday(2026,10)==25);
   CHECK(!FPNYDst(NY(2026,3,8,1,59)) && FPNYDst(NY(2026,3,8,3,0)) && FPNYDst(NY(2026,11,1,1,0)) && !FPNYDst(NY(2026,11,1,2,30)));
   CHECK(!FPEUDst(NY(2026,3,29,0,59)) && FPEUDst(NY(2026,3,29,1,0)) && !FPEUDst(NY(2026,10,25,1,0)));
   // NY+7 brokers keep New York 02:00 at server 09:00 all year.
   CHECK(FPNYToServer(NY(2026,1,15,2,0),1,2)==NY(2026,1,15,9,0) && FPNYToServer(NY(2026,7,15,2,0),1,2)==NY(2026,7,15,9,0));
   // GMT+2 with EU DST: 09:00 in winter and summer, 08:00 in the US/EU mismatch week.
   CHECK(FPNYToServer(NY(2026,1,15,2,0),3,2)==NY(2026,1,15,9,0));
   CHECK(FPNYToServer(NY(2026,3,10,2,0),3,2)==NY(2026,3,10,8,0));
   CHECK(FPNYToServer(NY(2026,7,15,2,0),3,2)==NY(2026,7,15,9,0));
   CHECK(FPNYToServer(NY(2026,7,15,9,30),2,0)==NY(2026,7,15,13,30));
   CHECK(FPServerToNY(NY(2026,3,10,8,0),3,2)==NY(2026,3,10,2,0) && FPServerToNY(NY(2026,7,15,9,0),1,2)==NY(2026,7,15,2,0));
   // Trading days roll at 17:00 New York; evening zones open on the previous calendar day.
   CHECK(FPTradingDay(NY(2026,11,16,16,59))==FPDaysFromCivil(2026,11,16) && FPTradingDay(NY(2026,11,16,17,0))==d17);
   CHECK(FPZoneNYStart(d17,1140)==NY(2026,11,16,19,0) && FPZoneNYEnd(NY(2026,11,16,19,0),1140,240)==NY(2026,11,17,4,0));
   CHECK(FPZoneNYStart(d17,1020)==NY(2026,11,16,17,0) && FPZoneNYStart(d17,0)==NY(2026,11,17,0,0));
   CHECK(FPZoneNYEnd(NY(2026,11,16,20,0),1200,0)==NY(2026,11,17,0,0) && FPZoneNYEnd(NY(2026,11,17,9,30),570,570)==NY(2026,11,17,9,30));

   // ---- time entry
   int mins=-1;
   CHECK(FPParseHHMM("9",mins) && mins==540);
   CHECK(FPParseHHMM("09:30",mins) && mins==570 && FPParseHHMM("930",mins) && mins==570 && FPParseHHMM("0930",mins) && mins==570);
   CHECK(FPParseHHMM(" 9.30 ",mins) && mins==570 && FPParseHHMM("9h30",mins) && mins==570 && FPParseHHMM("24:00",mins) && mins==0);
   CHECK(!FPParseHHMM("25:00",mins) && !FPParseHHMM("12:60",mins) && !FPParseHHMM("ab",mins) && !FPParseHHMM("",mins) && !FPParseHHMM("1:5",mins));
   CHECK(FPHHMM(570)=="09:30" && FPHHMM(0)=="00:00" && FPDuration(9*60)=="9 min" && FPDuration(66*60)=="1h 06m");

   // ---- default list: the seven sessions, the lecture's zones, sorted by trading-day time
   FPZoneConfig cfg;FPZoneDefaults(cfg,false);
   CHECK(cfg.count==33);
   string sessions[]={"Asian","London","New York","London AM","London PM","New York AM","New York PM"};
   {bool ok=true;for(int i=0;i<7;i++){int z=FindZone(cfg,sessions[i]);ok=ok && z>=0 && cfg.zones[z].group==0 && cfg.zones[z].enabled;}CHECK(ok);}
   CHECK(cfg.zones[FindZone(cfg,"London AM")].start==180 && cfg.zones[FindZone(cfg,"New York PM")].end==1020);
   CHECK(cfg.zones[FindZone(cfg,"Macro 09:50")].start==590 && cfg.zones[FindZone(cfg,"Macro 09:50")].end==610 && cfg.zones[FindZone(cfg,"Macro 02:33")].start==153);
   CHECK(!cfg.group_on[2] && cfg.zones[FindZone(cfg,"Midnight Open")].open_line==2 && cfg.zones[FindZone(cfg,"Asian KZ")].ends==1);
   FPZoneConfig idx_cfg;FPZoneDefaults(idx_cfg,true);
   CHECK(idx_cfg.group_on[2] && idx_cfg.zones[FindZone(idx_cfg,"NY AM KZ (indices)")].enabled && !idx_cfg.zones[FindZone(idx_cfg,"NY KZ")].enabled);
   FPZoneConfig sorted=cfg;FPZSortByTime(sorted);
   CHECK(sorted.zones[0].start>=1020 && sorted.zones[sorted.count-1].start<1020); // evening zones open the trading day

   // ---- settings file round trip and validation
   FPZoneConfig c2=cfg;c2.zones[3].stack=1;c2.zones[5].midline=true;
   CHECK(FPZWriteFile("t2.zones",c2));
   {FPZoneConfig r;CHECK(FPZReadFile("t2.zones",r) && r.zones[3].stack==1 && r.zones[5].midline && r.zones[4].stack==0 && !r.zones[4].midline);}
   // A file written by 1.62 (schema 1): no stack field, midline implied by the range box,
   // and edge markers that ignored their distance.
   {
    int f=FileOpen("old.zones",FILE_WRITE|FILE_BIN,'\t',0);
    FileWriteInteger(f,FPZ_MAGIC,4);FileWriteInteger(f,1,4);FileWriteInteger(f,1|2|4|32|64|128|256|512|1024,4);
    for(int g=0;g<FPZ_GROUPS;g++)FileWriteInteger(f,1|(11<<1),4);
    int head[]={10,62,0,2,0,8,11,0,2};for(int k=0;k<9;k++)FileWriteInteger(f,head[k],4);
    for(int z=0;z<2;z++)
      {
       WText(f,z==0?"Old KZ":"Old session");
       int v[]={120,300,2,1,(int)clrDodgerBlue,1,z==0?4:2,0,6,16,45,1,0};for(int k=0;k<13;k++)FileWriteInteger(f,v[k],4);
       FileWriteInteger(f,1|4,4);   // enabled + box
      }
    FileWriteInteger(f,FPZ_END,4);FileClose(f);
    FPZoneConfig old;CHECK(FPZReadFile("old.zones",old) && old.count==2);
    CHECK(old.zones[0].midline && old.zones[0].stack==0 && old.zones[0].distance==0);   // top-edge marker: distance reset
    CHECK(old.zones[1].midline && old.zones[1].distance==6);                            // above-high marker keeps its gap
    CHECK(old.cut==1 && old.fib_lower==0 && old.day_info);                             // no bits: Half, Full, day info on
   }
   {FPZoneConfig d;FPZoneDefaults(d,false);CHECK(d.cut==1 && d.fib_lower==0 && FPZ_SCHEMA==3);
    for(int cut=0;cut<3;cut++)for(int fl=0;fl<3;fl++)
      {
       d.cut=cut;d.fib_lower=fl;CHECK(FPZWriteFile("cut.zones",d));
       FPZoneConfig r;CHECK(FPZReadFile("cut.zones",r) && r.cut==cut && r.fib_lower==fl && r.alert_push==d.alert_push && r.hover==d.hover);
       // Earlier versions read flags bits 0-10 only; the defaults leave the new bits at 0,
       // exactly as 1.63 writes them.
       int flags=(int)((uchar)g_disk["cut.zones"][8]|((uchar)g_disk["cut.zones"][9]<<8)|((uchar)g_disk["cut.zones"][10]<<16)|((uchar)g_disk["cut.zones"][11]<<24));
       CHECK((flags&2047)==((d.enabled?1:0)|(d.upcoming?2:0)|(d.fill?4:0)|(d.gradient?8:0)|(d.fade_old?16:0)|(d.lines_full?32:0)|(d.declutter?64:0)|(d.highlight?128:0)|(d.hover?256:0)|(d.alert_sound?512:0)|(d.alert_push?1024:0)));
       if(cut==1 && fl==0)CHECK((flags>>11)==0);
      }
   }
   CHECK(FPZWriteFile("t.zones",cfg));
   FPZoneConfig back;CHECK(FPZReadFile("t.zones",back));
   {bool ok=back.count==cfg.count && back.days_back==cfg.days_back && back.alert_push==cfg.alert_push && back.group_tf[3]==cfg.group_tf[3];
    for(int i=0;i<cfg.count && ok;i++)ok=back.zones[i].name==cfg.zones[i].name && back.zones[i].start==cfg.zones[i].start && back.zones[i].end==cfg.zones[i].end
       && back.zones[i].ink==cfg.zones[i].ink && back.zones[i].marker==cfg.zones[i].marker && back.zones[i].ends==cfg.zones[i].ends && back.zones[i].open_line==cfg.zones[i].open_line;
    CHECK(ok);}
   g_disk["t.zones"][12]^=0x7F;CHECK(!FPZReadFile("t.zones",back));   // corrupted flags/limits are rejected

   // ---- occurrences: last N trading days, weekends skipped, upcoming only for today
   g_zact=cfg;g_zact.broker_mode=1;g_zact.days_back=3;ZoneResolveBroker();
   CHECK(g_zmode==1);
   g_test_now=(datetime)FPNYToServer(NY(2026,11,16,10,15),1,2);           // Monday 10:15 New York
   ZonesBuild();
   int asian=FindZone(g_zact,"Asian"),pm=FindZone(g_zact,"NY PM KZ");
   {int days=0,pmn=0;bool weekend=false;
    for(int i=0;i<g_zocc_n;i++){if(g_zocc[i].zone==asian)days++;if(g_zocc[i].zone==pm)pmn++;int dw=FPDow(g_zocc[i].day);if(dw==0 || dw==6)weekend=true;}
    CHECK(days==1 && pmn==1 && !weekend);}
   {int i=-1;for(int k=0;k<g_zocc_n;k++)if(g_zocc[k].zone==asian)i=k;
    CHECK(i>=0 && g_zocc[i].ts==(datetime)NY(2026,11,16,2,0) && g_zocc[i].te==(datetime)NY(2026,11,16,11,0));} // Sunday 19:00 NY = Monday 02:00 server
   g_zact.upcoming=false;ZonesBuild();
   {int pmn=0;for(int i=0;i<g_zocc_n;i++)if(g_zocc[i].zone==pm)pmn++;CHECK(pmn==0);}
   g_zact.upcoming=true;g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);ZonesBuild();
   {int pmn=0,fut=0;for(int i=0;i<g_zocc_n;i++)if(g_zocc[i].zone==pm){pmn++;if(g_zocc[i].future)fut++;}CHECK(pmn==2 && fut==1);}

   // ---- M1 data: exact high/low/open, holidays, liquidity sweeps
   MakeBars(FPNYToServer(NY(2026,11,16,0,0),1,2),(long)g_test_now);
   int lk=FindZone(g_zact,"London KZ");
   {int i=-1;for(int k=0;k<g_zocc_n;k++)if(g_zocc[k].zone==lk && g_zocc[k].day==(int)d17)i=k;
    CHECK(i>=0 && ZoneData(i,g_test_now) && g_zocc[i].state==1);
    double hi=-1,lo=9;for(auto& b:g_bars)if(b.time>=g_zocc[i].ts && b.time<g_zocc[i].te){hi=std::max(hi,b.high);lo=std::min(lo,b.low);}
    CHECK(std::fabs(g_zocc[i].hi-hi)<1e-12 && std::fabs(g_zocc[i].lo-lo)<1e-12 && !ZoneData(i,g_test_now));
    // A spike above the London high after the zone ends is detected as the high being taken.
    MqlRates spike{};spike.time=g_zocc[i].te+30*60;spike.open=hi;spike.high=hi+0.01;spike.low=lo+0.0001;spike.close=hi;
    for(auto& b:g_bars)if(b.time==spike.time)b=spike;
    g_zocc[i].scan_to=0;CHECK(ZoneExtend(i,g_test_now) && g_zocc[i].hi_taken==spike.time);}
   {int i=g_zocc_n++;ArrayResize(g_zocc,g_zocc_n);g_zocc[i]=g_zocc[0];g_zocc[i].ts=(datetime)NY(2026,10,1,9,0);g_zocc[i].te=g_zocc[i].ts+3600;g_zocc[i].state=0;
    CHECK(!ZoneData(i,g_test_now) && g_zocc[i].state==2);g_zocc_n--;}   // no bars long ago: treated as a holiday

   // ---- live state and the Zones button
   ZoneLiveState(g_test_now);
   CHECK(g_zlive_on && g_zlive_ink==clrOrange);                          // London Close KZ is the shortest live zone at 10:15
   CHECK(g_zbutton_tip.find("Live: London Close KZ")!=string::npos && g_zbutton_tip.find("Next: Macro 10:50 in 35 min")!=string::npos);
   CHECK(g_zbutton_tip.find("Server 17:15")!=string::npos);   // the clock shown (1.72.05): server time to start with
   g_zact.clock=1;ZoneLiveState(g_test_now);CHECK(g_zbutton_tip.find("New York 10:15")!=string::npos);g_zact.clock=0;ZoneLiveState(g_test_now);

   // ---- alerts: once per zone and day across charts, within the start minute
   int nyk=FindZone(g_zact,"NY Lunch");g_zact.zones[nyk].alert=true;
   g_test_now=(datetime)FPNYToServer(NY(2026,11,17,12,0),1,2)+20;
   ZoneAlerts(g_test_now);CHECK(g_sounds==1 && g_pushes==1);
   ZoneAlerts(g_test_now+30);CHECK(g_sounds==1);                          // another chart: already claimed
   ZoneAlerts(g_test_now+300);CHECK(g_sounds==1);                         // outside the window
   g_zact.alert_lead=5;g_test_now=(datetime)FPNYToServer(NY(2026,11,17,13,25),1,2);
   int pmk=FindZone(g_zact,"NY PM KZ");g_zact.zones[pmk].alert=true;
   ZoneAlerts(g_test_now);CHECK(g_sounds==2 && g_pushes==2);g_zact.alert_lead=0;

   // ---- compositing: translucent layers blend instead of overwriting
   {MQLArr<FPLayer> layers;layers.v.resize(2);
    FPLayerSet(layers[0],0,9,0,9,(color)0xFF0000,(color)0xFF0000,.5,.5,0);     // blue
    FPLayerSet(layers[1],5,14,0,9,(color)0x0000FF,(color)0x0000FF,.5,.5,0);    // red on top
    MQLArr<FPSeg> segs;int n=FPComposeSegments(layers,2,100,100,segs);
    CHECK(n==3 && segs[1].x0==5 && segs[1].x1==9 && segs[1].argb==0xBFAA0055 && segs[0].argb==0x800000FF && segs[2].argb==0x80FF0000);
    CHECK(segs[0].argb1==segs[0].argb && segs[1].argb1==segs[1].argb);        // flat cells
    layers[0].ink=0x0000FF;layers[0].ink2=0x0000FF;layers[1].ink=0xFF0000;layers[1].ink2=0xFF0000;   // red under blue: order matters
    n=FPComposeSegments(layers,2,100,100,segs);CHECK(n==3 && segs[1].argb==0xBF5500AA);
    // A Fib fill (kind 1) under zone shading (kind 0): the cut removes part of the Fib's
    // opacity inside the zone only.
    FPLayerSet(layers[0],0,9,0,9,(color)0xFF0000,(color)0xFF0000,.5,.5,1);     // blue Fib
    FPLayerSet(layers[1],5,14,0,9,(color)0x0000FF,(color)0x0000FF,.5,.5,0);    // red zone on top
    n=FPComposeSegments(layers,2,100,100,segs,0.0);CHECK(n==3 && segs[1].argb==0xBFAA0055);
    n=FPComposeSegments(layers,2,100,100,segs,0.5);CHECK(n==3 && segs[1].argb==0x9FCC0033 && segs[0].argb==0x800000FF);
    n=FPComposeSegments(layers,2,100,100,segs,1.0);CHECK(n==3 && segs[1].argb==0x80FF0000 && segs[0].argb==0x800000FF);
    // A colour gradient: the cell keeps its top and bottom colours, drawn row by row.
    FPLayerSet(layers[0],0,9,0,10,(color)0x0000FF,(color)0xFF0000,1,1,1);     // red at the top, blue at the bottom
    n=FPComposeSegments(layers,1,100,100,segs);CHECK(n==1 && segs[0].argb==0xFFFF0000 && segs[0].argb1==0xFF0000FF);
    CHECK(FPLerpARGB(0xFFFF0000,0xFF0000FF,0.5)==0xFF800080);
    g_rects.clear();g_rec=true;DrawLayers(g_fill_canvas,layers,1,100,100);g_rec=false;
    CHECK(g_rects.size()==11 && FillAt(3,0)==0xFFFF0000 && FillAt(3,10)==0xFF0000FF && FillAt(3,5)==0xFF800080);
    // At low opacity a tall gradient needs few bands, and every band stays within one
    // visible step of the exact row colour.
    FPLayerSet(layers[0],0,9,0,599,(color)0x0000FF,(color)0xFF0000,.12,.12,1);
    g_rects.clear();g_rec=true;DrawLayers(g_fill_canvas,layers,1,100,1000);g_rec=false;
    {bool ok=g_rects.size()<=40;
     for(int y=0;y<600 && ok;y+=7)
       {
        uint got=FillAt(3,y),want=RefARGB(FPBlend((color)0x0000FF,(color)0xFF0000,y/599.0),31);
        ok=((got>>24)==31);
        for(int sh=0;sh<=16 && ok;sh+=8)ok=std::abs((int)((got>>sh)&255)-(int)((want>>sh)&255))*31/255<=1;
       }
     CHECK(ok);}
    // A zone's opacity gradient: few bands, each one step of opacity or less from the next.
    FPLayerSet(layers[0],0,9,0,1079,(color)0x00AAFF,(color)0x00AAFF,.08,.012,0);
    g_rects.clear();g_rec=true;DrawLayers(g_fill_canvas,layers,1,100,1080);g_rec=false;
    {bool ok=g_rects.size()>=10 && g_rects.size()<=30 && (FillAt(3,0)>>24)>=19 && (FillAt(3,1079)>>24)<=4;
     for(int y=1;y<1080 && ok;y++)ok=std::abs((int)(FillAt(3,y)>>24)-(int)(FillAt(3,y-1)>>24))<=1;
     CHECK(ok);}
    }

   // ---- marker strips: every zone has its own rectangle; overlaps step apart; placement honoured
   FPZoneDefaults(g_zact,false);g_height=600;g_width=1600;
   g_zocc_n=0;g_zvis_n=0;ArrayResize(g_zocc,16);ArrayResize(g_zvis,16);
   auto add=[&](const string& name,int s0,int s1)
     {int z=FindZone(g_zact,name),i=g_zocc_n++,v=g_zvis_n++;g_zocc[i].zone=z;g_zocc[i].ts=(datetime)((1000+s0)*60);g_zocc[i].te=(datetime)((1000+s1)*60);
      g_zocc[i].state=1;g_zocc[i].live=false;g_zocc[i].future=false;g_zocc[i].age=0;
      g_zvis[v].occ=i;g_zvis[v].x0=400+s0;g_zvis[v].x1=400+s1;g_zvis[v].yh=100;g_zvis[v].yl=300;g_zvis[v].yo=FP_OFF;};
   add("Asian",-300,240);add("London",180,720);add("New York",480,1020);add("London AM",180,420);
   add("London PM",420,720);add("New York AM",480,720);add("New York PM",720,1020);
   auto overlap=[&](int p,int q){return !(g_zmark[p].x0>g_zmark[q].x1 || g_zmark[q].x0>g_zmark[p].x1) && g_zmark[p].y0<g_zmark[q].y1 && g_zmark[q].y0<g_zmark[p].y1;};
   auto check_sep=[&](int anchor,int dist)
     {
      for(int z=0;z<7;z++){g_zact.zones[z].marker=anchor;g_zact.zones[z].distance=dist;g_zact.zones[z].stack=0;g_zact.zones[z].height=15;}
      ZonesLayout();
      bool ok=g_zmark_n==7;
      for(int p=0;p<g_zmark_n;p++)
        {
         ok=ok && g_zmark[p].y1-g_zmark[p].y0==16;                       // its own height: nothing wraps it
         for(int q=p+1;q<g_zmark_n;q++)ok=ok && !overlap(p,q);           // never shares a rectangle
        }
      // The first strip placed (longest, earliest: Asian) sits exactly at its distance;
      // London overlaps it and steps one row away; touching AM/PM strips share a row.
      int A=MarkOfZone(FindZone(g_zact,"Asian")),L=MarkOfZone(FindZone(g_zact,"London"));
      int LA=MarkOfZone(FindZone(g_zact,"London AM")),LP=MarkOfZone(FindZone(g_zact,"London PM"));
      int expect=anchor==1?300+dist:(anchor==2?100-dist-16:(anchor==3?g_height-dist-16:dist));
      int step=(anchor==1 || anchor==4)?18:-18;
      ok=ok && g_zmark[A].y0==expect && g_zmark[L].y0==expect+step && g_zmark[LA].y0==g_zmark[LP].y0;
      return ok;
     };
   CHECK(check_sep(3,0));CHECK(check_sep(4,0));CHECK(check_sep(1,6));CHECK(check_sep(2,6));CHECK(check_sep(3,10));
   // A fixed strip stays exactly where its distance puts it; automatic ones keep clear of it.
   {int lz=FindZone(g_zact,"London");g_zact.zones[lz].stack=1;g_zact.zones[lz].distance=40;
    for(int z=0;z<7;z++)if(z!=lz){g_zact.zones[z].marker=3;g_zact.zones[z].distance=0;g_zact.zones[z].stack=0;}
    g_zact.zones[lz].marker=3;ZonesLayout();
    int L=MarkOfZone(lz);bool ok=g_zmark[L].y0==g_height-40-16;
    for(int q=0;q<g_zmark_n;q++)if(q!=L)ok=ok && !overlap(q,L);
    CHECK(ok);g_zact.zones[lz].stack=0;}
   // Sharing even one pixel column is an overlap: London PM moved onto London AM's last column.
   {int la=FindZone(g_zact,"London AM"),lp=FindZone(g_zact,"London PM"),vp=-1;
    for(int z=0;z<7;z++){g_zact.zones[z].marker=3;g_zact.zones[z].distance=0;g_zact.zones[z].stack=0;}
    for(int v=0;v<g_zvis_n;v++)if(g_zocc[g_zvis[v].occ].zone==lp)vp=v;
    g_zvis[vp].x0--;ZonesLayout();
    int A=MarkOfZone(la),P=MarkOfZone(lp);CHECK(g_zmark[A].x1==g_zmark[P].x0 && g_zmark[A].y0!=g_zmark[P].y0 && !overlap(A,P));
    g_zvis[vp].x0++;}
   // Two fixed strips both stay exactly at their distance, even on top of each other, and
   // automatic strips keep clear of them even where they would otherwise come first.
   {int lz=FindZone(g_zact,"London"),nz=FindZone(g_zact,"New York");
    for(int z=0;z<7;z++){g_zact.zones[z].marker=3;g_zact.zones[z].distance=0;g_zact.zones[z].stack=0;}
    g_zact.zones[lz].stack=1;g_zact.zones[nz].stack=1;ZonesLayout();
    int L=MarkOfZone(lz),N=MarkOfZone(nz);bool ok=g_zmark[L].y0==g_height-16 && g_zmark[N].y0==g_height-16;
    for(int q=0;q<g_zmark_n;q++)if(q!=L && q!=N)ok=ok && !overlap(q,L) && !overlap(q,N);
    CHECK(ok);g_zact.zones[lz].stack=0;g_zact.zones[nz].stack=0;}

   // ---- end-to-end render smoke test (AddressSanitizer build)
   FPZoneDefaults(g_zcfg,false);g_zcfg.broker_mode=1;g_zcfg.zones[FindZone(g_zcfg,"Asian KZ")].ends=1;
   g_zact=g_zcfg;g_zocc_dirty=true;g_tf=4;g_view_scale=2;g_view_max=1.2;g_cull_ok=false;
   g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);
   MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
   g_xy_t0=FPNYToServer(NY(2026,11,16,18,0),1,2);
   g_owner=true;for(int f=0;f<30;f++){g_dirty=true;Render();}
   CHECK(g_zvis_n>0 && g_zmark_n>0 && g_zfill_n>0 && g_zfill_sig!=0);
   {int k=MarkOfZone(FindZone(g_zact,"London"));CHECK(k>=0);
    int occ=-1,kind=-1;CHECK(FindZoneAt((g_zmark[k].x0+g_zmark[k].x1)/2,(g_zmark[k].y0+g_zmark[k].y1)/2,occ,kind) && kind==0 && g_zocc[occ].zone==FindZone(g_zact,"London"));
    MQLArr<string> lines;color accent=clrNONE;ZoneTip(occ,kind,lines,accent);
    CHECK(ArraySize(lines)>=6 && lines[0]=="London" && lines[2]=="New York\t03:00 - 12:00" && accent==g_zact.zones[FindZone(g_zact,"London")].ink);}
   // Hovering the Asian KZ midline and its extended high gives line tooltips. Make the data
   // unambiguous first: Monday's high untaken for 3 hours, the Midnight Open a little lower.
   {int az=FindZone(g_zact,"Asian KZ"),mo=FindZone(g_zact,"Midnight Open"),v=-1;
    for(int i=0;i<g_zocc_n;i++)
      {
       if(g_zocc[i].zone==az && g_zocc[i].day==(int)d17)
         {g_zocc[i].hi_taken=g_zocc[i].te+3*3600;g_zocc[i].lo_taken=0;g_zocc[i].hi=1.1150;g_zocc[i].lo=1.0950;}  // 60 px tall, low untaken
       if(g_zocc[i].zone==mo && g_zocc[i].day==(int)d17)g_zocc[i].op-=0.002;
      }
    g_dirty=true;Render();
    for(int q=0;q<g_zvis_n;q++){int i=g_zvis[q].occ;if(g_zocc[i].zone==az && g_zocc[i].day==(int)d17 && g_zvis[q].yh!=FP_OFF)v=q;}
    CHECK(v>=0);
    if(v>=0)
      {
       int i=g_zvis[v].occ,occ=-1,kind=-1,ym=(g_zvis[v].yh+g_zvis[v].yl)/2;MQLArr<string> lines;color accent=clrNONE;
       CHECK(FindZoneAt((g_zvis[v].x0+g_zvis[v].x1)/2,ym,occ,kind) && occ==i && kind==3);
       ZoneTip(occ,kind,lines,accent);
       CHECK(lines[1]=="50% of the range (midline)" && lines[2]=="Price	"+DoubleToString((g_zocc[i].hi+g_zocc[i].lo)/2,_Digits));
       CHECK(g_zvis[v].xh==g_zvis[v].x1+180);                                   // extended to the taken time
       CHECK(FindZoneAt(g_zvis[v].x1+60,g_zvis[v].yh,occ,kind) && occ==i && kind==5);
       ZoneTip(occ,kind,lines,accent);
       bool status=false,server=false;for(int q=0;q<ArraySize(lines);q++){if(lines[q]=="Status\tTaken 10:00")status=true;if(lines[q].rfind("Server\t",0)==0)server=true;}
       CHECK(lines[1]=="Range high, extended" && status && server && lines[2]=="Price\t"+DoubleToString(g_zocc[i].hi,_Digits));
       // New York time (1.72.05: Zones window, Visualization): taken 03:00 New York, a day after the zone's Monday
       g_zact.clock=1;ZoneTip(occ,kind,lines,accent);status=false;server=false;bool ny=false;
       for(int q=0;q<ArraySize(lines);q++){if(lines[q]=="Status\tTaken 03:00 New York, Tue")status=true;if(lines[q].rfind("Server\t",0)==0)server=true;if(lines[q].rfind("New York\t",0)==0)ny=true;}
       CHECK(status && ny && !server);g_zact.clock=0;
       CHECK(!FindZoneAt(g_zvis[v].x1+240,g_zvis[v].yh,occ,kind) || kind!=5);       // beyond the sweep: no longer this line
       CHECK(FindZoneAt(g_zvis[v].x0+3,g_zvis[v].yl,occ,kind) && kind==2);        // range box edge
       // The untaken low runs on to the right edge, past the swept high.
       CHECK(g_zvis[v].xl==g_width-1);
       CHECK(FindZoneAt(g_zvis[v].x1+240,g_zvis[v].yl,occ,kind) && occ==i && kind==6);
       ZoneTip(occ,kind,lines,accent);
       bool open=false;for(int q=0;q<ArraySize(lines);q++)if(lines[q]=="Status\tNot taken yet")open=true;
       CHECK(lines[1]=="Range low, extended" && open && lines[2]=="Price\t"+DoubleToString(g_zocc[i].lo,_Digits));
       // A line answers within 3 px, not further.
       int xm=(g_zvis[v].x0+g_zvis[v].x1)/2;
       CHECK(FindZoneAt(xm,ym+3,occ,kind) && occ==i && kind==3);
       CHECK(!FindZoneAt(xm,ym+8,occ,kind) || kind!=3);
       // The 50% line has its own switch: drawn and hoverable without the box, gone without the switch.
       g_zact.zones[az].box=false;g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       int on_rows=RowPieces(ym,g_zvis[v].x0+1,g_zvis[v].x1-1);
       CHECK(g_zvis[v].occ==i && FindZoneAt(xm,ym,occ,kind) && occ==i && kind==3);
       g_zact.zones[az].box=true;g_zact.zones[az].midline=false;g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       int off_rows=RowPieces(ym,g_zvis[v].x0+1,g_zvis[v].x1-1);
       CHECK(on_rows>off_rows);
       CHECK(g_zvis[v].occ==i && (!FindZoneAt(xm,ym,occ,kind) || kind!=3));
       g_zact.zones[az].midline=true;g_dirty=true;Render();
      }
    int w=-1;
    for(int q=0;q<g_zvis_n;q++){int i=g_zvis[q].occ;if(g_zocc[i].zone==mo && g_zocc[i].day==(int)d17 && g_zvis[q].yo!=FP_OFF)w=q;}
    CHECK(w>=0);
    if(w>=0){int occ=-1,kind=-1;CHECK(FindZoneAt(g_zvis[w].x0+40,g_zvis[w].yo,occ,kind) && kind==4);}}
   for(int i=0;i<200;i++){g_zmark_n=0;Render();}                       // repeated frames stay stable
   CHECK(g_zmark_n>0);

   // ---- shading (1.64): Fib and zone fills blend in one pass, zones on top
   {
    auto fibrect=[&](int slot,ENUM_TIMEFRAMES tf,color ink,int opacity,long x0,long x1,double p0,double p1)
      {
       FPSetup &s=g_sets[slot];MakeFib(s,900+slot,"Shade",false,tf);
       s.ta=(datetime)(g_xy_t0+x0*60);s.tb=(datetime)(g_xy_t0+x1*60);s.left=s.ta;s.right=s.tb;s.pa=p0;s.pb=p1;
       s.fill=true;s.fill_rays=false;s.gradient=false;s.fill_top=ink;s.fill_bottom=ink;s.opacity=opacity;
      };
    auto shade=[&](){g_rects.clear();g_rec=true;g_fill_sig=0;g_dirty=true;Render();g_rec=false;};
    g_selected=-1;g_editor=false;
    // A red H4 range over the London KZ column (x 478-657); y 270-330.
    fibrect(0,PERIOD_H4,(color)0x0000FF,30,240,840,1.11,1.09);g_count=1;
    g_zact.cut=0;shade();
    uint fib=FillAt(420,300),zone=FillAt(560,100),both=FillAt(560,300);
    CHECK(fib!=0 && zone!=0 && both!=0 && fib!=both);
    CHECK(Near(both,RefOver(fib,zone)));                                   // the killzone blends over the range
    g_zact.cut=2;shade();CHECK(FillAt(560,300)==zone && FillAt(420,300)==fib); // Clear: no Fib shading inside zones
    g_zact.cut=1;shade();{uint half=FillAt(560,300);CHECK((half>>24)>(zone>>24) && (half>>24)<(both>>24));}
    // Changing a setting alone redraws the shading (no forced redraw here).
    auto frame=[&](){g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;};
    g_zact.cut=2;frame();CHECK(FillAt(560,300)==zone);
    g_zact.fib_lower=2;frame();CHECK(FillAt(420,300)==0);
    g_sets[0].source_tf=PERIOD_M5;frame();CHECK(FillAt(420,300)==fib);          // its own timeframe changes the outcome
    g_sets[0].source_tf=PERIOD_H4;g_zact.fib_lower=0;g_zact.cut=1;
    // Order: the weekly range underneath, the H4 range on top, whatever the list order.
    g_zact.enabled=false;g_zact.cut=1;
    fibrect(1,PERIOD_W1,(color)0xFF0000,30,600,1100,1.10,1.08);g_count=2;  // blue weekly, y 300-360
    shade();
    uint red=FillAt(420,300),blue=FillAt(1000,350),mix=FillAt(700,320);
    CHECK(red!=0 && blue!=0 && Near(mix,RefOver(blue,red)) && !Near(mix,RefOver(red,blue)));
    // Same timeframe: list order, the selected Fib on top.
    g_sets[1].source_tf=PERIOD_H4;shade();CHECK(Near(FillAt(700,320),RefOver(red,blue)));
    g_selected=0;shade();CHECK(Near(FillAt(700,320),RefOver(blue,red)));g_selected=-1;
    // Below a Fib's own timeframe (this chart is M5): Full, Faint (a third) or Off.
    g_count=1;fibrect(0,PERIOD_H4,(color)0x0000FF,60,240,840,1.11,1.09);
    g_zact.fib_lower=0;shade();CHECK((FillAt(420,300)>>24)==153);
    CHECK(FibShadeFactor(g_sets[0])==1.0);
    g_zact.fib_lower=1;shade();CHECK((FillAt(420,300)>>24)==51);
    g_zact.fib_lower=2;shade();CHECK(FillAt(420,300)==0);
    g_sets[0].source_tf=PERIOD_M5;shade();CHECK((FillAt(420,300)>>24)==153); // drawn on this timeframe: as set
    g_sets[0].source_tf=PERIOD_M1;shade();CHECK((FillAt(420,300)>>24)==153); // drawn on a lower one: as set
    g_zact.fib_lower=0;
    // A gradient fill keeps its exact colour on every row.
    fibrect(0,PERIOD_H4,(color)0x0000FF,100,240,840,1.11,1.09);g_sets[0].gradient=true;g_sets[0].fill_bottom=(color)0xFF0000;
    shade();
    for(int y=270;y<=330;y+=10)CHECK(Near(FillAt(420,y),RefARGB(FPBlend((color)0x0000FF,(color)0xFF0000,(y-270)/60.0),255),1));
    // A range running off the top of the chart keeps its gradient anchored to its real top.
    fibrect(0,PERIOD_H4,(color)0x0000FF,100,240,840,1.25,1.09);g_sets[0].gradient=true;g_sets[0].fill_bottom=(color)0xFF0000;   // y -150..330
    shade();
    CHECK(Near(FillAt(420,0),RefARGB(FPBlend((color)0x0000FF,(color)0xFF0000,150/480.0),255),1));
    fibrect(0,PERIOD_H4,(color)0x0000FF,100,240,840,1.11,1.09);g_sets[0].gradient=true;g_sets[0].fill_bottom=(color)0xFF0000;
    // ... and still does under a zone, where the zone blends on top.
    g_zact.enabled=true;g_zact.cut=0;shade();
    CHECK(Near(FillAt(560,280),RefOver(RefARGB(FPBlend((color)0x0000FF,(color)0xFF0000,10/60.0),255),FillAt(560,100))));
    g_count=0;g_zact=g_zcfg;g_dirty=true;Render();
   }

   // ---- Zones window: tabs, table edits, popups, palette, presets, apply
   g_zstore="mem.zones";SaveZones();CHECK(FileIsExist("mem.zones",0));
   OpenZones();CHECK(g_zeditor && g_zedit.count==33);
   {g_dirty=true;Render();int lz=FindZone(g_zedit,"London"),k=MarkOfZone(lz);CHECK(k>=0);
    int cx=(g_zmark[k].x0+g_zmark[k].x1)/2,cy=(g_zmark[k].y0+g_zmark[k].y1)/2,old=g_zedit.zones[lz].distance;
    int gap=g_height-g_zmark[k].y1;                                       // where it is now (after auto stacking)
    CHECK(ZoneDragBegin(cx,cy) && g_zdrag);
    ZoneDragMove(cx,cy-30);CHECK(g_zedit.zones[lz].distance==gap+30 && g_zedit.zones[lz].stack==1 && g_zact.zones[lz].distance==gap+30);
    ZoneDragEnd();CHECK(!g_zdrag);
    g_dirty=true;Render();k=MarkOfZone(lz);CHECK(g_zmark[k].y1==g_height-(gap+30));        // drawn exactly where it was dropped
    CHECK(ZoneDragBegin((g_zmark[k].x0+g_zmark[k].x1)/2,(g_zmark[k].y0+g_zmark[k].y1)/2));
    ZoneDragMove(cx,cy-80);CancelDrag();CHECK(!g_zdrag && g_zedit.zones[lz].distance==gap+30); // Esc restores
    g_zedit.zones[lz].distance=old;g_zedit.zones[lz].stack=0;ZonePreview(false);
    CloseZones();CHECK(!ZoneDragBegin(cx,cy));OpenZones();}                                    // only while the window is open
   {int lz=FindZone(g_zedit,"London");
    int om=g_zedit.zones[lz].marker,od=g_zedit.zones[lz].distance,os=g_zedit.zones[lz].stack;
    for(int a=1;a<=4;a++)
      {
       g_zedit.zones[lz].marker=a;g_zedit.zones[lz].distance=10;g_zedit.zones[lz].stack=1;ZonePreview(false);
       g_dirty=true;Render();
       int k=-1;for(int q=0;q<g_zmark_n;q++)if(g_zocc[g_zvis[g_zmark[q].vis].occ].zone==lz && g_zmark[q].anchor==a && g_zmark[q].x0>=0)k=q;
       CHECK(k>=0);if(k<0)continue;
       int occ=g_zvis[g_zmark[k].vis].occ,cx=(g_zmark[k].x0+g_zmark[k].x1)/2,cy=(g_zmark[k].y0+g_zmark[k].y1)/2,y0=g_zmark[k].y0;
       int away=(a==1 || a==4)?20:-20;                                      // further from price / the edge
       CHECK(ZoneDragBegin(cx,cy));ZoneDragMove(cx,cy+away);ZoneDragEnd();
       CHECK(g_zedit.zones[lz].distance==30 && g_zedit.zones[lz].stack==1);
       g_dirty=true;Render();
       int k2=-1;for(int q=0;q<g_zmark_n;q++)if(g_zvis[g_zmark[q].vis].occ==occ)k2=q;
       CHECK(k2>=0 && g_zmark[k2].y0==y0+away);
      }
    g_zedit.zones[lz].marker=3;g_zedit.zones[lz].distance=0;g_zedit.zones[lz].stack=0;ZonePreview(false);
    g_dirty=true;Render();int k=MarkOfZone(lz);CHECK(k>=0);
    int cx=(g_zmark[k].x0+g_zmark[k].x1)/2,cy=(g_zmark[k].y0+g_zmark[k].y1)/2;
    CHECK(ZoneDragBegin(cx,cy));ZoneDragMove(cx,cy-2);ZoneDragEnd();                        // a plain click changes nothing
    CHECK(!g_zdrag && g_zedit.zones[lz].distance==0 && g_zedit.zones[lz].stack==0);
    CHECK(ZoneDragBegin(cx,cy));ZoneDragMove(cx,cy-50);CHECK(g_zedit.zones[lz].stack==1 && g_zedit.zones[lz].distance>0);
    CancelDrag();CHECK(!g_zdrag && g_zedit.zones[lz].distance==0 && g_zedit.zones[lz].stack==0 && g_zact.zones[lz].stack==0);
    // The Esc key during a drag undoes only the drag: the window stays open with its other edits.
    int ol=g_zedit.zones[lz].label;g_zedit.zones[lz].label=2;ZonePreview(false);
    g_dirty=true;Render();k=MarkOfZone(lz);CHECK(k>=0);
    cx=(g_zmark[k].x0+g_zmark[k].x1)/2;cy=(g_zmark[k].y0+g_zmark[k].y1)/2;
    CHECK(ZoneDragBegin(cx,cy));ZoneDragMove(cx,cy-50);
    {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}
    CHECK(!g_zdrag && g_zeditor && g_zedit.zones[lz].distance==0 && g_zedit.zones[lz].stack==0 && g_zedit.zones[lz].label==2);
    // Closing the window mid-drag (a hotkey) also ends the drag cleanly.
    CHECK(ZoneDragBegin(cx,cy));ZoneDragMove(cx,cy-50);CloseZones();
    CHECK(!g_zdrag && !g_zeditor && g_zedit.zones[lz].stack==0);OpenZones();
    // Resting on a strip pauses chart scrolling, so a drag starts without panning the chart.
    g_dirty=true;Render();k=MarkOfZone(lz);cx=(g_zmark[k].x0+g_zmark[k].x1)/2;cy=(g_zmark[k].y0+g_zmark[k].y1)/2;
    ReleaseScroll();HandlePointer(cx,cy,false);CHECK(g_scroll_held);
    int ex=-1,ey=-1;
    for(int yy=5;yy<g_height && ex<0;yy+=7)for(int xx=5;xx<g_width && ex<0;xx+=37)if(!HitUI(xx,yy) && FindZoneMarkAt(xx,yy)<0){ex=xx;ey=yy;}
    CHECK(ex>=0);HandlePointer(ex,ey,false);CHECK(!g_scroll_held);
    CloseZones();HandlePointer(cx,cy,false);CHECK(!g_scroll_held);OpenZones();      // not without the window
    g_zedit.zones[lz].label=ol;
    g_zedit.zones[lz].marker=om;g_zedit.zones[lz].distance=od;g_zedit.zones[lz].stack=os;ZonePreview(false);}
   {int keep_rows=g_rows;g_rows=6;g_ztab=2;g_ui_dirty=true;BuildUI();                       // smallest window
    int note=RegFind(UIS("Z.FillNote")),save=RegFind(UIS("Z.Save"));
    CHECK(RegFind(UIS("Z.Cut2"))>=0 && RegFind(UIS("Z.Ftf2"))>=0 && note>=0 && save>=0 && g_reg[note].y+U(16)<=g_reg[save].y);
    g_rows=keep_rows;}
   for(int t=0;t<4;t++){g_ztab=t;g_ui_dirty=true;BuildUI();}
   CHECK(RegFind(UIS("Z.Tab3"))>=0 && RegFind(UIS("Z.Name0"))>=0 && RegFind(UIS("T.Zones"))>=0);
   CHECK(HitUI(g_panel_x+U(400),g_panel_y+U(100)));
   ZonesClick("Flt1");BuildUI();CHECK(g_zfilter==0 && RegFind(UIS("Z.Name7"))<0);   // sessions only
   ZonesClick("Flt0");BuildUI();
   // Typing a new start time and harvesting it.
   ObjectSetString(0,UIS("Z.Start1"),OBJPROP_TEXT,"2:30");CHECK(HarvestZoneEdits() && g_zedit.zones[1].start==150);
   ObjectSetString(0,UIS("Z.Start1"),OBJPROP_TEXT,"99:99");CHECK(!HarvestZoneEdits() && g_zedit.zones[1].start==150);
   ObjectSetString(0,UIS("Z.Start1"),OBJPROP_TEXT,"03:00");HarvestZoneEdits();BuildUI();
   ZoneMarkerPopup(1);CHECK(g_popup==14);ZonePopupClick(Obj("Q.Pos4"));CHECK(g_zedit.zones[1].marker==4);
   ZonePopupClick(Obj("Q.DistUp"));CHECK(g_zedit.zones[1].distance==2);ZonePopupClick(Obj("Q.Done"));CHECK(g_popup==0);
   ZonePopupClick(Obj("Q.St1"));                                         // (popup already closed: ignored)
   ZoneMarkerPopup(1);ZonePopupClick(Obj("Q.St1"));CHECK(g_zedit.zones[1].stack==1);ZonePopupClick(Obj("Q.St0"));CHECK(g_zedit.zones[1].stack==0);ClosePopup();
   ZoneMorePopup(1);ZonePopupClick(Obj("Q.Box"));CHECK(g_zedit.zones[1].box && !g_zedit.zones[1].midline);
   ZonePopupClick(Obj("Q.Mid"));CHECK(g_zedit.zones[1].midline);ZonePopupClick(Obj("Q.Open1"));CHECK(g_zedit.zones[1].open_line==1);ClosePopup();
   Dropdown(10,1);CHECK(g_popup==10 && g_popup_items==6);DropdownChoice(5);ClosePopup();CHECK(g_zedit.zones[1].style==5);
   g_ztab=0;BuildUI();Dropdown(13,-1);CHECK(g_popup==13);DropdownChoice(3);ClosePopup();CHECK(g_zedit.broker_mode==3);
   Palette(-1001);CHECK(g_popup==3);PickApply(clrRed);CHECK(g_zedit.zones[1].ink==clrRed);
   ZonesClick("Add");CHECK(g_zedit.count==34 && g_zedit.zones[33].group==1);
   ZonesClick("Remove33");CHECK(g_zedit.count==33);
   ZonesClick("Grp2");CHECK(g_zedit.group_on[2]);
   ZonesClick("TfDn3");CHECK(g_zedit.group_tf[3]==3);
   ZonesClick("Mode2");CHECK(g_zedit.fill_mode==2);
   ZonesClick("Cut2");CHECK(g_zedit.cut==2 && g_zact.cut==2 && g_zcfg.cut==1);         // live preview, not committed
   ZonesClick("Ftf1");CHECK(g_zedit.fib_lower==1 && g_zact.fib_lower==1);
   CHECK(g_zcfg.zones[1].ink!=clrRed);                                   // nothing committed yet
   PresetBrowser(false);CHECK(g_preset_zones && g_preset_count==2 && g_preset_names[0]==FPZ_BUILTIN_FX);
   ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,FPZ_BUILTIN_IDX);PresetDelete();CHECK(g_preset_count==2 && g_texts[Obj("R.Message")]=="Built-in presets can't be deleted.");
   ClosePopup();
   ZonesClick("Apply");CHECK(g_zcfg.zones[1].ink==clrRed && g_zcfg.broker_mode==3 && g_zeditor);
   FPZoneConfig reread;CHECK(FPZReadFile("mem.zones",reread) && reread.zones[1].ink==clrRed && reread.cut==2 && reread.fib_lower==1);
   g_preset_name=FPZ_BUILTIN_IDX;g_preset_save=false;ZonePresetAction();
   CHECK(g_zedit.zones[FindZone(g_zedit,"NY AM KZ (indices)")].enabled && g_zedit.broker_mode==3); // broker time kept
   CHECK(g_zedit.cut==2 && g_zedit.fib_lower==1);                                       // and the Fib-shading settings
   ZonesClick("Cancel");CHECK(!g_zeditor && g_zact.zones[1].ink==clrRed);
   g_zcfg.enabled=true;ToggleZonesShown();CHECK(!g_zcfg.enabled);ToggleZonesShown();CHECK(g_zcfg.enabled);

   // ---- drawing types (1.65): detection from the two anchors
   auto bars=[](std::vector<std::array<double,4>> v)
     {MQLArr<MqlRates> r;for(size_t i=0;i<v.size();i++){MqlRates m{};m.time=(datetime)(3600000+3600*i);m.open=v[i][0];m.high=v[i][1];m.low=v[i][2];m.close=v[i][3];r.v.push_back(m);}return r;};
   auto kind=[](MQLArr<MqlRates>& c,int ia,double pa,int ib,double pb,int want,int want_dir)
     {int dir=-1;int k=FPDetectKind(c,ia,pa,ib,pb,1e-6,dir);return k==want && dir==want_dir;};
   {
    auto fvg=bars({{100,101.2,99.2,100.8},{100.8,101.5,99.9,100.4},{100.4,102,100.1,101.6},{101.4,106,101.2,105.6},{105.3,107,103.4,106.6}});
    CHECK(kind(fvg,2,102,4,103.4,FPK_FVG,1));
    CHECK(kind(fvg,4,103.4,2,102,FPK_FVG,1));                              // either drawing direction
    CHECK(kind(fvg,2,102.5,4,103.4,FPK_NONE,0));                           // an anchor off the candle's prices
    auto fvgd=bars({{106,106.8,105.6,106.4},{106.4,106.9,105.9,106.1},{106.1,106.4,105,105.3},{105.5,105.7,101.4,101.8},{101.9,103.6,101,101.4}});
    CHECK(kind(fvgd,2,105,4,103.6,FPK_FVG,2));
    auto vi=bars({{100,100.8,99.3,99.6},{99.6,100.5,99,100.2},{100.2,101.9,100,101.6},{102.6,104,101.8,103.7}});
    CHECK(kind(vi,2,101.6,3,102.6,FPK_VI,1));
    CHECK(kind(vi,2,101.6,3,101.8,FPK_NONE,0));                            // body to wick is not an imbalance
    CHECK(kind(vi,2,101.9,3,101.8,FPK_KR,0));                              // a high and a lower low: a (small) key range
    auto uf=bars({{100,100.9,99.4,100.6},{100.6,101,99.8,100.2},{100.2,101.6,99.9,101.3},{101.1,105,100.9,104.6},{105.2,106.4,103,106}});
    CHECK(kind(uf,2,101.6,4,105.2,FPK_UFVG,1));                            // the FVG plus its imbalance
    CHECK(kind(uf,2,101.6,4,103,FPK_FVG,1));                               // just the FVG's own edges
    CHECK(kind(uf,2,101.3,4,105.2,FPK_UFVG,1));                            // body edge to body edge with one imbalance
    auto nogap=bars({{100,100.6,99.4,100.3},{100.3,101.9,100.1,101.2},{101.5,103.4,101.3,103},{102.9,104.2,101.7,103.9}});
    CHECK(kind(nogap,1,101.2,3,102.9,FPK_NONE,0));                         // one imbalance and no FVG: nothing
    auto ufd=bars({{106,106.6,105.5,106.2},{106.2,106.5,105.2,105.6},{105.2,105.4,101.6,102},{102.1,103.8,101.2,101.5}});
    CHECK(kind(ufd,1,105.6,3,103.8,FPK_UFVG,2));
    auto spb=bars({{100,100.7,99.3,100.5},{100.5,100.9,99.9,100.1},{100.1,101.5,99.8,101.2},{101.6,105,101.3,104.6},{105.1,106.3,103,105.9}});
    CHECK(kind(spb,2,101.2,4,105.1,FPK_SPB,1));                            // outer edge to outer edge of the two imbalances
    CHECK(kind(spb,2,101.5,4,103,FPK_FVG,1));
    auto spb2=bars({{100,100.6,99.4,100.3},{100.3,101.9,100.1,101.2},{101.5,103.4,101.3,103},{103.3,104.2,101.7,103.9}});
    CHECK(kind(spb2,1,101.2,3,103.3,FPK_SPB,1));                           // no FVG needed: candles 1 and 3 overlap
    auto ob=bars({{103,103.4,101.9,102.2},{102.2,102.6,100.8,101.1},{101.1,101.5,99.6,100.4}});
    CHECK(kind(ob,2,99.6,2,101.1,FPK_OB,1));                               // down-close candle, low to open
    CHECK(kind(ob,2,99.6,2,101.5,FPK_OB,1));                               // high to low
    CHECK(kind(ob,2,100.4,2,101.1,FPK_OB,1));                              // body only
    CHECK(kind(ob,2,101.5,2,100.4,FPK_OB,1));                              // high to close: body and upper wick
    auto obu=bars({{99,100.2,98.7,99.9},{99.9,101.1,99.6,100.8},{100.8,102.5,100.5,101.9}});
    CHECK(kind(obu,2,102.5,2,100.8,FPK_OB,2));                             // up-close candle, high to open
    auto pw=bars({{101.7,102.6,101.4,102.4},{102.4,105.2,101.6,101.9}});
    CHECK(kind(pw,1,105.2,1,102.4,FPK_PW,0));
    auto dw=bars({{102.7,103,102,102.3},{102.2,103.2,99,102.9}});
    CHECK(kind(dw,1,99,1,102.2,FPK_DW,0));
    auto kr=bars({{101,101.4,99.6,99.9},{99.9,100.3,98.8,100.1},{100.1,101.9,99.8,101.6},{101.6,103,101.2,102.7},{102.7,104.4,102.3,104}});
    CHECK(kind(kr,1,98.8,4,104.4,FPK_KR,0) && kind(kr,4,104.4,1,98.8,FPK_KR,0));
    CHECK(kind(kr,1,100.3,4,102.3,FPK_NONE,0));                            // a high below a low across 4 candles
    CHECK(kind(kr,4,104.4,-1,0,FPK_KH,0) && kind(kr,1,98.8,-1,0,FPK_KL,0) && kind(kr,1,99.9,-1,0,FPK_NONE,0));
   }
   // ---- factory styles, colours by timeframe, names
   {
    FPSetup f;FPFactoryStyle(FPK_FVG,f);
    bool ok=f.count==12 && !f.fill && f.ray_right && f.label_h==1 && f.label_float && f.base_color==clrNONE && !f.diagonal;
    double want[]={0,.125,.25,.375,.5,.62,.625,.705,.75,.79,.875,1};
    int style[]={STYLE_DASH,STYLE_DASHDOTDOT,STYLE_DASHDOT,STYLE_DASHDOTDOT,STYLE_DOT,STYLE_SOLID,STYLE_DASHDOTDOT,STYLE_SOLID,STYLE_DASHDOT,STYLE_SOLID,STYLE_DASHDOTDOT,STYLE_DASH};
    bool on[]={true,false,true,false,true,false,false,false,true,false,false,true};
    for(int i=0;i<12 && ok;i++)ok=f.levels[i].value==want[i] && f.levels[i].style==style[i] && f.levels[i].enabled==on[i];
    CHECK(ok);
    CHECK(f.levels[0].description=="%n" && f.levels[5].description=="62" && f.levels[7].description=="70.5" && f.levels[9].description=="79" && f.levels[4].description=="");
    CHECK(f.levels[5].ink==clrWhite && f.levels[7].ink==clrWhite && f.levels[9].width==1);
    FPSetup o;FPFactoryStyle(FPK_OB,o);CHECK(o.levels[0].style==STYLE_SOLID && o.levels[11].style==STYLE_SOLID && o.levels[2].style==STYLE_DASHDOT && o.levels[4].style==STYLE_DOT);
    FPSetup k;FPFactoryStyle(FPK_KH,k);CHECK(k.hline && k.count==1 && k.levels[0].style==STYLE_SOLID && k.levels[0].description=="%n");
    CHECK(FPTierColor(PERIOD_MN1)==InpColorMN && FPTierColor(PERIOD_W1)==InpColorW1 && FPTierColor(PERIOD_D1)==InpColorD1);
    CHECK(FPTierColor(PERIOD_H12)==InpColorH4 && FPTierColor(PERIOD_H4)==InpColorH4 && FPTierColor(PERIOD_H3)==InpColorH1 && FPTierColor(PERIOD_H1)==InpColorH1);
    CHECK(FPTierColor(PERIOD_M30)==InpColorM15 && FPTierColor(PERIOD_M15)==InpColorM15 && FPTierColor(PERIOD_M12)==InpColorM5 && FPTierColor(PERIOD_M5)==InpColorM5);
    CHECK(FPTierColor(PERIOD_M4)==InpColorM1 && FPTierColor(PERIOD_M1)==InpColorM1);
    CHECK(FPTierWidth(PERIOD_MN1)==2 && FPTierWidth(PERIOD_D1)==2 && FPTierWidth(PERIOD_H12)==1 && FPTierWidth(PERIOD_M1)==1);
    CHECK(InpColorMN==(color)(255|102<<8|184<<16) && InpColorM1==(color)(140|140<<8|140<<16));   // the measured palette
    CHECK(FPLevelNumber(.705)=="70.5" && FPLevelNumber(.62)=="62");
   }
   // ---- created drawings: type, direction, name, colours, widths, the tag on top
   g_bars.clear();
   {
    double v[][4]={{106,106.8,105.6,106.4},{106.4,106.9,105.9,106.1},{106.1,106.4,105,105.3},{105.5,105.7,101.4,101.8},{101.9,103.6,101,101.4},{101.4,103,101.1,102.8},{102.8,104,102.6,103.9}};
    for(int i=0;i<7;i++){MqlRates m{};m.time=(datetime)(7200000+i*14400);m.open=v[i][0];m.high=v[i][1];m.low=v[i][2];m.close=v[i][3];g_bars.push_back(m);}
   }
   FPSetup fv;NewSetup(fv);fv.source_tf=PERIOD_H4;fv.ta=g_bars[2].time;fv.pa=105;fv.tb=g_bars[4].time;fv.pb=103.6;fv.left=fv.ta;fv.right=fv.tb;
   AutoType(fv);
   CHECK(fv.kind==FPK_FVG && fv.dir==2 && fv.name.rfind("H4 FVG ",0)==0 && !fv.fill && fv.ray_right && fv.count==12);
   CHECK(fv.levels[0].ink==InpColorH4 && fv.levels[0].width==1 && fv.levels[5].ink==clrWhite && fv.base_color==InpColorH4);
   CHECK(fv.levels[11].description=="%n" && fv.levels[0].description=="");    // 100% (candle 1's low) is the upper edge here
   CHECK(LevelText(fv.levels[11],105,fv.name)==fv.name);
   {
    FPSetup d;NewSetup(d);d.source_tf=PERIOD_D1;d.ta=g_bars[2].time;d.pa=105;d.tb=g_bars[4].time;d.pb=103.6;d.left=d.ta;d.right=d.tb;AutoType(d);
    CHECK(d.levels[0].width==2 && d.levels[0].ink==InpColorD1 && d.levels[5].width==1 && d.name.rfind("D1 FVG",0)==0);
    FPSetup u;NewSetup(u);u.source_tf=PERIOD_H4;u.ta=g_bars[1].time;u.pa=106.5;u.tb=g_bars[3].time;u.pb=102;u.left=u.ta;u.right=u.tb;AutoType(u);
    CHECK(u.kind==FPK_NONE && u.levels[0].style==STYLE_SOLID && u.name=="H4 Fib 1");                 // unmatched: KR style
    // A line drawn on a template's 50% level keeps its price once it becomes a one-level KH.
    FPSetup l;NewSetup(l);l.source_tf=PERIOD_H1;l.hline=true;l.count=1;DefaultLevel(l.levels[0],.5);
    l.pb=106.4;l.pa=107.4;l.left=g_bars[1].time;l.right=l.left+36000;l.ta=l.left;l.tb=l.right;l.ray_right=true;
    AutoType(l);
    CHECK(l.kind==FPK_KH && l.count==1 && LineLevel(l)==0 && std::fabs(FPLevelPrice(l.pa,l.pb,l.levels[0].value)-106.9)<1e-9 && l.name=="H1 KH 1" && l.ray_right);
    FPSetup ld;NewSetup(ld);ld.source_tf=PERIOD_H1;ld.hline=true;ld.count=1;DefaultLevel(ld.levels[0],0);
    ld.pb=106.9;ld.pa=107.9;ld.left=g_bars[1].time;ld.right=ld.left+36000;ld.ta=ld.left;ld.tb=ld.right;ld.ray_right=false;
    AutoType(ld);CHECK(ld.kind==FPK_KH && !ld.ray_right);                     // a line dragged to length stays that length
    FPSetup mn;NewSetup(mn);mn.source_tf=PERIOD_MN1;mn.kind=FPK_KR;CHECK(FPDefaultName(mn)=="MN KR 1");
    mn.source_tf=PERIOD_H4;mn.kind=FPK_FVG;mn.dir=1;CHECK(FPDefaultName(mn)=="H4 FVG 1 "+Glyph(0x25B2));
    mn.dir=2;CHECK(FPDefaultName(mn)=="H4 FVG 1 "+Glyph(0x25BC));mn.dir=0;CHECK(FPDefaultName(mn)=="H4 FVG 1");
   }
   // ---- saved with the drawing; files from earlier versions read as untyped and unused
   {
    FPSetup a=fv;a.kind=FPK_KR;a.dir=1;a.used=true;a.used_ray=true;
    int f=FileOpen("rt.bin",FILE_WRITE|FILE_BIN,'\t',0);WriteSetup(f,a);FileWriteInteger(f,0,4);FileClose(f);
    FPSetup b;f=FileOpen("rt.bin",FILE_READ|FILE_BIN,'\t',0);bool ok=ReadSetup(f,b);FileClose(f);
    CHECK(ok && b.kind==FPK_KR && b.dir==1 && b.used && b.used_ray && b.name==a.name);
    a.kind=FPK_NONE;a.dir=0;a.used=false;a.used_ray=false;
    f=FileOpen("rt.bin",FILE_WRITE|FILE_BIN,'\t',0);WriteSetup(f,a);FileWriteInteger(f,0,4);FileClose(f);
    f=FileOpen("rt.bin",FILE_READ|FILE_BIN,'\t',0);ok=ReadSetup(f,b);FileClose(f);
    CHECK(ok && b.kind==FPK_NONE && !b.used);
   }
   // ---- used: stops at the first candle that traded into it, fades, and extends again
   {
    datetime keep_now=g_test_now;g_test_now=g_bars[6].time+60;
    FPSetup s=fv;MarkUsed(s,true);
    CHECK(s.used && s.used_ray && !s.ray_right && s.right==g_bars[6].time);   // bar 6 is the first back into the gap
    MarkUsed(s,false);CHECK(!s.used && s.ray_right);
    FPSetup r=fv;r.kind=FPK_KR;MarkUsed(r,true);CHECK(r.used && r.right>r.left);   // a range stops at the latest bar
    MQLArr<string> lines;color accent=clrNONE;FibTip(s,0,lines,accent);
    bool status=false;for(int q=0;q<ArraySize(lines);q++)if(lines[q]=="Status\tUsed")status=true;CHECK(!status);
    MarkUsed(s,true);FibTip(s,0,lines,accent);status=false;for(int q=0;q<ArraySize(lines);q++)if(lines[q]=="Status\tUsed")status=true;CHECK(status);
    g_test_now=keep_now;
    // A used drawing is drawn faded.
    g_count=1;FPSetup &z=g_sets[0];MakeFib(z,77,"Faded",false,PERIOD_H1);
    z.ta=(datetime)(g_xy_t0+60*100);z.tb=(datetime)(g_xy_t0+60*300);z.left=z.ta;z.right=z.tb;z.pa=1.14;z.pb=1.13;
    auto alpha_at=[&](int y){int faded=0,full=0;for(auto& q:g_rects)if(!q.fill && q.y0<=y && y<=q.y1 && q.x0>=100 && q.x1<=300){if((q.c>>24)==FP_USED_ALPHA)faded++;else if((q.c>>24)==255)full++;}return std::make_pair(faded,full);};
    z.used=true;g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    auto u1=alpha_at(180);CHECK(u1.first>0 && u1.second==0);
    z.used=false;g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    auto u2=alpha_at(180);CHECK(u2.first==0 && u2.second>0);
   }
   // ---- Fibo levels tab: sort, all widths, level groups, drag a row, defaults, used
   {
    g_count=1;g_sets[0]=fv;g_selected=0;g_store="mem.bin";OpenEditor();CHECK(g_editor);
    g_tab=2;g_page=0;g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("E.Drag1"))>=0 && RegFind(UIS("E.Sort"))>=0 && RegFind(UIS("E.AllWidth"))>=0 && RegFind(UIS("E.Group2"))>=0);
    Click(UIS("E.Sort"));Click(UIS("E.Sort"));
    CHECK(g_edit.levels[0].value==1 && g_edit.levels[11].value==0);           // high to low
    Click(UIS("E.Sort"));CHECK(g_edit.levels[0].value==0);
    Click(UIS("E.AllWidth"));CHECK(g_popup==2 && g_popup_row==-1);DropdownChoice(2);ClosePopup();
    {bool w3=true;for(int i=0;i<g_edit.count;i++)w3=w3 && g_edit.levels[i].width==3;CHECK(w3);}
    CHECK(FPGroupState(g_edit,2)==2);Click(UIS("E.Group2"));CHECK(FPGroupState(g_edit,2)==1);
    Click(UIS("E.Group2"));CHECK(FPGroupState(g_edit,2)==2);Click(UIS("E.Group3"));CHECK(FPGroupState(g_edit,3)==1);
    g_ui_dirty=true;BuildUI();
    double moved=g_edit.levels[1].value;
    int ri=RegFind(UIS("E.Drag1"));CHECK(ri>=0);
    if(ri>=0)
      {
       int hx=g_reg[ri].x+2,hy=g_reg[ri].y+2;
       LevelDragMouse(hx,hy,true,false);CHECK(g_lvdrag && g_lvdrag_from==1);
       LevelDragMouse(hx,LevelRowY(3)+5,true,true);CHECK(g_lvdrag_to==3 && RegFind(UIS("E.Drop"))>=0);
       LevelDragMouse(hx,LevelRowY(3)+5,false,true);CHECK(!g_lvdrag && g_edit.levels[3].value==moved && RegFind(UIS("E.Drop"))<0);
       Click(UIS("E.Sort"));CHECK(g_edit.levels[3].value==moved);              // the release does not click the button under it
      }
    g_ignore_editor_click_until=0;
    Click(UIS("E.Defaults"));CHECK(g_edit.count==12 && g_edit.levels[1].value==.125 && g_edit.levels[1].width==1 && !g_edit.levels[1].enabled);
    g_tab=0;g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("E.Used"))>=0);                 // the Common tab
    Click(UIS("E.Used"));CHECK(g_edit.used && !g_edit.ray_right);g_ui_dirty=true;BuildUI();
    Click(UIS("E.Used"));CHECK(!g_edit.used && g_edit.ray_right);
    CloseEditor();
   }
   // ---- built-in presets: installed once, deletable, restorable; they colour by timeframe
   {
    string folder="FibonacciPro\\Presets\\";
    for(int i=0;i<FP_BUILTIN_COUNT;i++)g_disk.erase(folder+FPBuiltinName(i)+".fpp");
    g_disk.erase(FP_BUILTIN_MARKER);
    FPInstallBuiltinsOnce();
    bool all=FileIsExist(FP_BUILTIN_MARKER,0);for(int i=0;i<FP_BUILTIN_COUNT;i++)all=all && FileIsExist(folder+FPBuiltinName(i)+".fpp",0);CHECK(all);
    g_disk.erase(folder+"VI.fpp");FPInstallBuiltinsOnce();CHECK(!FileIsExist(folder+"VI.fpp",0));   // a deleted built-in stays deleted
    FPSetup ote;CHECK(ReadPreset(folder+"KR + OTE.fpp",ote) && FPGroupState(ote,3)==1 && ote.base_color==clrNONE);
    g_count=1;g_sets[0]=fv;g_selected=0;OpenEditor();PresetBrowser(false);CHECK(RegFind(Obj("R.Restore"))>=0);
    Click(Obj("R.Restore"));CHECK(!FileIsExist(folder+"VI.fpp",0));                // first click only asks
    Click(Obj("R.Restore"));CHECK(FileIsExist(folder+"VI.fpp",0));
    // Your own FVG preset is the style of new FVGs (here with the octants on).
    FPSetup mine;FPFactoryStyle(FPK_FVG,mine);for(int i=0;i<mine.count;i++)if(FPInGroup(mine.levels[i].value,2))mine.levels[i].enabled=true;
    CHECK(WritePreset(folder+"FVG.fpp",mine));
    FPSetup s2;NewSetup(s2);s2.source_tf=PERIOD_H4;s2.ta=g_bars[2].time;s2.pa=105;s2.tb=g_bars[4].time;s2.pb=103.6;s2.left=s2.ta;s2.right=s2.tb;
    AutoType(s2);CHECK(s2.kind==FPK_FVG && FPGroupState(s2,2)==1 && s2.levels[1].ink==InpColorH4);
    // Loading a built-in colours by timeframe; a preset with its own colours keeps them.
    ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,"OB");PresetAction();
    CHECK(g_edit.levels[0].style==STYLE_SOLID && g_edit.levels[0].ink==InpColorH4 && g_edit.base_color==InpColorH4);
    FPSetup red;FPFactoryStyle(FPK_KR,red);red.base_color=clrRed;for(int i=0;i<red.count;i++)red.levels[i].ink=clrRed;
    CHECK(WritePreset(folder+"Red.fpp",red));
    PresetBrowser(false);ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,"Red");PresetAction();CHECK(g_edit.levels[0].ink==clrRed);
    // Saving from a drawing in its timeframe colour keeps the preset coloured by timeframe.
    FPResetLevels(g_edit);CHECK(FPUsesTierInk(g_edit));
    PresetBrowser(true);ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,"Mine");PresetAction();
    FPSetup back;CHECK(ReadPreset(folder+"Mine.fpp",back) && back.base_color==clrNONE);
    ClosePopup();CloseEditor();
   }
   // ---- drawing with the mouse: the type, style and name arrive on release
   {
    g_count=0;g_selected=-1;g_editor=false;g_list=false;g_popup=0;g_store="mem.bin";g_owner=true;
    Arm();CHECK(g_armed);
    BeginMouse(200,180);MoveMouse(400,240);EndMouse(400,240);
    CHECK(g_count==1 && g_sets[0].name=="H1 Fib 1" && g_sets[0].count==12 && !g_sets[0].fill && g_sets[0].levels[0].style==STYLE_SOLID);
    Arm();BeginMouse(300,200);EndMouse(300,200);                              // a single click: a line
    CHECK(g_count==2 && g_sets[1].hline && g_sets[1].name=="H1 Line 1" && g_sets[1].count==1 && g_sets[1].levels[0].ink==InpColorH1);
    g_count=0;g_selected=-1;
   }
   // ---- drawings list: the type column and the Used switch
   {
    g_count=1;g_sets[0]=fv;g_sets[0].used=false;g_selected=-1;g_list=true;g_editor=false;g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("L.Used0"))>=0 && g_texts[UIS("L.Type0")]=="FVG");
    ListClick("L.Used0");CHECK(g_sets[0].used && !g_sets[0].ray_right);
    ListClick("L.Used0");CHECK(!g_sets[0].used && g_sets[0].ray_right);
    g_list=false;g_count=0;g_ui_dirty=true;
   }

   // ======================================================== 1.66: lot size & risk
   // ---- the calculation
   {
    CHECK(FPLotDigits(0.01)==2 && FPLotDigits(0.1)==1 && FPLotDigits(1)==0 && FPLotDigits(0.05)==2 && FPLotDigits(0.001)==3);
    int f=9;
    CHECK(std::fabs(FPRiskLots(100,20,1,0,0.01,100,0.01,f)-5.0)<1e-12 && f==0);        // US100: 20 points at 1 USD per point
    CHECK(std::fabs(FPRiskLots(100,30,1,0,0.01,100,0.01,f)-3.33)<1e-12 && f==0);       // rounded down, never up
    CHECK(std::fabs(FPRiskLots(100,20,1,5,0.01,100,0.01,f)-4.0)<1e-12 && f==0);        // commission adds to the loss
    CHECK(FPRiskLots(0.1,20,1,0,0.01,100,0.01,f)==0 && f==1);                          // below the minimum volume
    CHECK(FPRiskLots(1,20,1,0,0.1,100,0.01,f)==0 && f==1);                             // 0.05 lots with a 0.1 minimum
    CHECK(std::fabs(FPRiskLots(3,20,1,0,0.1,100,0.01,f)-0.15)<1e-12 && f==0);          // above it, the 0.01 step applies
    CHECK(std::fabs(FPRiskLots(1e6,1,1,0,0.01,100,0.01,f)-100)<1e-12 && f==2);         // capped at the maximum
    CHECK(std::fabs(FPRiskLots(100,30,1,0,0.1,100,0.1,f)-3.3)<1e-12 && f==0);          // a 0.1 step
    CHECK(std::fabs(FPRiskLots(70,7,1,0,0.01,100,0.01,f)-10.0)<1e-12);                 // an exact quotient is not a step short
    CHECK(std::fabs(FPRiskLots(100,0.0020,100000,0,0.01,100,0.01,f)-0.5)<1e-12);       // EURUSD: 20 pips at 10 USD per pip
    CHECK(FPRiskLots(100,0,1,0,0.01,100,0.01,f)==0 && f==-1);
    CHECK(FPRiskLots(0,10,1,0,0.01,100,0.01,f)==0 && f==-1 && FPRiskLots(100,10,0,0,0.01,100,0.01,f)==0 && f==-1);
    // Over random cases: the loss never exceeds the risk, and one more step would.
    bool safe=true;unsigned seed=7;
    for(int i=0;i<20000;i++)
      {
       seed=seed*1103515245+12345;double risk=1+(seed%100000)/10.0;
       seed=seed*1103515245+12345;double dist=0.0001+(seed%50000)/1000.0;
       seed=seed*1103515245+12345;double value=0.01+(seed%100000)/10.0;
       seed=seed*1103515245+12345;double comm=(seed%20)/2.0;
       double steps[]={0.01,0.1,1,0.05};double step=steps[(seed>>8)%4];
       double lots=FPRiskLots(risk,dist,value,comm,0,0,step,f),per=dist*value+comm;
       if(f==0 && lots*per>risk*(1+1e-6))safe=false;
       if(f==0 && (lots+step)*per<=risk*(1-1e-6))safe=false;
       if(f==1 && step*per<=risk*(1-1e-6))safe=false;
      }
    CHECK(safe);
    CHECK(FPRiskAmount(0,150,1,0,10000,9000)==150 && FPRiskAmount(1,0,1.5,0,10000,9000)==150 && FPRiskAmount(2,0,1,0,10000,9000)==90 && FPRiskAmount(3,0,0.5,50000,10000,9000)==250);
    CHECK(FPRiskSide(true,0,1.0990,1.1000,1.1001)==1 && FPRiskSide(true,0,1.1010,1.1000,1.1001)==-1 && FPRiskSide(true,0,1.10005,1.1000,1.1001)==0 && FPRiskSide(true,0,1.0,0,0)==0);
    CHECK(FPRiskSide(false,1.1,1.09,0,0)==1 && FPRiskSide(false,1.1,1.11,0,0)==-1 && FPRiskSide(false,1.1,1.1,0,0)==0);
    CHECK(FPRiskEntry(true,1,0,1.1000,1.1001)==1.1001 && FPRiskEntry(true,-1,0,1.1000,1.1001)==1.1000 && FPRiskEntry(false,1,1.05,1.1,1.1001)==1.05);
    CHECK(std::fabs(FPTargetPrice(100,90,2)-120)<1e-12 && std::fabs(FPTargetPrice(100,110,2)-80)<1e-12);
    CHECK(std::fabs(FPTargetR(100,90,125)-2.5)<1e-12 && std::fabs(FPTargetR(100,110,85)-1.5)<1e-12 && FPTargetR(100,100,120)==0);
    CHECK(FPNormTick(18000.13,0.25,2)==18000.25 && FPNormTick(18000.12,0.25,2)==18000.0 && FPNormTick(1.234567,0.00001,5)==1.23457);
    MQLArr<double> r;
    CHECK(FPParseRList("2",r,8)==1 && r[0]==2);
    CHECK(FPParseRList("3 1 2",r,8)==3 && r[0]==1 && r[1]==2 && r[2]==3);
    CHECK(FPParseRList(" 1.5, 3;5 ",r,8)==3 && r[0]==1.5 && r[2]==5 && FPRListText(r,3)=="1.5 3 5");
    CHECK(FPParseRList("2 2",r,8)==1 && FPParseRList("",r,8)==0 && FPParseRList("abc",r,8)==-1 && FPParseRList("-1",r,8)==-1);
    CHECK(FPParseRList("0",r,8)==-1 && FPParseRList("101",r,8)==-1 && FPParseRList("1 2 3 4 5 6 7 8 9 10",r,8)==8 && r[7]==8);
    CHECK(FPMoney(12345.678)=="12,345.68" && FPMoney(-1234.5)=="-1,234.50" && FPMoney(999)=="999.00" && FPMoney(1000)=="1,000.00");
    CHECK(FPMoney(0)=="0.00" && FPMoney(1234567)=="1,234,567.00" && FPMoney(-0.001)=="0.00");
    CHECK(FPRNum(2)=="2" && FPRNum(1.5)=="1.5" && FPRNum(10)=="10" && RiskNumText(0.0125)=="0.0125" && RiskNumText(100)=="100");
    double v=0;bool dis=false;
    CHECK(FPValueDecide(5,2,1,10,v,dis)==1 && v==5 && dis);               // your own value first
    CHECK(FPValueDecide(0,2,1,10,v,dis)==2 && v==2 && dis);               // then the calibration
    CHECK(FPValueDecide(0,0,1,10,v,dis)==0 && v==0 && dis);               // methods that disagree: no size
    CHECK(FPValueDecide(0,0,1,1.01,v,dis)==3 && v==1.01 && !dis);         // agreeing methods: the larger
    CHECK(FPValueDecide(0,0,1,1.03,v,dis)==0 && dis);                     // 3% apart is a disagreement
    CHECK(FPValueDecide(0,0,1,0,v,dis)==4 && v==1 && FPValueDecide(0,0,0,3,v,dis)==5 && v==3 && FPValueDecide(0,0,0,0,v,dis)==0);
    CHECK(FPPendingName(1,1.09,1.1,1.1001)=="BUY LIMIT" && FPPendingName(1,1.11,1.1,1.1001)=="BUY STOP");
    CHECK(FPPendingName(-1,1.11,1.1,1.1001)=="SELL LIMIT" && FPPendingName(-1,1.09,1.1,1.1001)=="SELL STOP");
    CHECK(FPIsFiat("USD") && FPIsFiat("JPY") && !FPIsFiat("XAU") && !FPIsFiat("US"));
    // a fourth shortcut
    int key=0;bool c=false,s2=false,a=false;
    CHECK(ParseHotkey(InpRiskHotkey,key,c,s2,a) && key=='R' && c && s2 && !a);
    g_risk_key='R';g_risk_ctrl=true;g_risk_shift=true;g_risk_alt=false;CHECK(!ShortcutsClash());
    g_risk_key='K';CHECK(ShortcutsClash());g_risk_key='R';
   }
   // ---- risk settings: one file per account, verified on save, damaged files refused
   {
    FPRiskConfig c;FPRDefaults(c);
    CHECK(c.mode==1 && c.percent==1 && c.entry==0 && c.targets=="2" && c.add_r=="3" && c.count==0);
    c.mode=3;c.percent=0.5;c.base=50000;c.entry=1;c.targets="1 2 3";
    CHECK(FPRSymSet(c,"US100",0,1.0) && FPRSymSet(c,"EURUSD",7,0) && c.count==2);
    CHECK(FPRCommission(c,"EURUSD")==7 && FPRManual(c,"US100")==1.0 && FPRManual(c,"XAU")==0 && FPRCommission(c,"XAU")==0);
    CHECK(FPRWriteFile("rt.risk",c));
    FPRiskConfig d;FPRDefaults(d);
    CHECK(FPRReadFile("rt.risk",d) && d.mode==3 && d.base==50000 && d.entry==1 && d.targets=="1 2 3" && d.count==2 && d.syms[1].symbol=="EURUSD" && d.syms[1].commission==7);
    CHECK(FPRSymSet(c,"US100",0,0) && c.count==1 && c.syms[0].symbol=="EURUSD");      // nothing of its own left: removed
    string keep=g_disk["rt.risk"];g_disk["rt.risk"]=keep.substr(0,keep.size()-3);
    FPRiskConfig e;FPRDefaults(e);CHECK(!FPRReadFile("rt.risk",e) && e.mode==1);
    g_disk["rt.risk"]=keep;
    FPRiskConfig full;FPRDefaults(full);bool ok=true;
    for(int i=0;i<FPR_MAX_SYMS;i++)ok=ok && FPRSymSet(full,"S"+std::to_string(i),1,0);
    CHECK(ok && !FPRSymSet(full,"NEW",1,0) && FPRSymSet(full,"S5",2,0) && FPRCommission(full,"S5")==2);
   }
   // ---- calibration file (same code as the script): verified, damaged files refused
   {
    MQLArr<FPCalib> list;ArrayResize(list,2);
    list[0].symbol="US100";list[0].profit_ccy="USD";list[0].account_ccy="USD";list[0].value_profit=1;list[0].value_account=1;
    list[0].contract=1;list[0].tick_size=0.01;list[0].tick_value=0.1;list[0].time=1000;
    list[1]=list[0];list[1].symbol="DE40";list[1].profit_ccy="EUR";list[1].value_account=1.08;
    CHECK(FPCSave("c.calib",list,2));
    MQLArr<FPCalib> back;CHECK(FPCLoad("c.calib",back)==2 && back[1].symbol=="DE40" && back[1].value_account==1.08 && back[0].time==1000);
    CHECK(FPCFind(back,2,"DE40")==1 && FPCFind(back,2,"XX")==-1);
    string keep=g_disk["c.calib"];g_disk["c.calib"]=keep+"x";CHECK(FPCLoad("c.calib",back)==-1 && ArraySize(back)==0);
    g_disk["c.calib"]=keep;CHECK(FPCLoad("missing.calib",back)==-1);
   }
   // ---- the value of a lot: contract size checked against the tick value; calibration; your own value
   {
    ClearMarket();g_acc_ccy="USD";g_server="Test-Server";g_login=1234;
    AddSym("EURUSD","EUR","USD",SYMBOL_CALC_MODE_FOREX,1.1,1.1001,5,0.00001,1.0,100000,true);
    AddSym("US100","USD","USD",SYMBOL_CALC_MODE_CFDINDEX,18000,18001,2,0.01,0.1,1,true);       // the broker's tick value is 10x too high
    AddSym("DE40","EUR","EUR",SYMBOL_CALC_MODE_CFDINDEX,19000,19002,1,0.1,0.11,1,true);          // 0.1 x 1 x 1.10 = 0.11 USD
    AddSym("USDJPY","USD","JPY",SYMBOL_CALC_MODE_FOREX,150,150.01,3,0.001,0.6666,100000,true);
    AddSym("GBPUSD","GBP","USD",SYMBOL_CALC_MODE_FOREX,1.25,1.2501,5,0.00001,1.0,100000,false); // not in Market Watch
    string sym0=_Symbol;int dig0=_Digits;double pt0=_Point;
    FPRDefaults(g_rcfg);g_reditor=false;g_disk.erase(FPCFile());
    _Symbol="EURUSD";g_rconv_key="";RiskLoadCalibration(true);RiskRefreshValue();
    CHECK(std::fabs(g_rval.contract-100000)<1e-6 && std::fabs(g_rval.tick-100000)<1e-6 && !g_rcal_found);
    double v=0;bool dis=false;
    CHECK(FPValueDecide(0,g_rval.calib,g_rval.contract,g_rval.tick,v,dis)==3 && !dis);
    CHECK(g_rsym.fx && std::fabs(RiskPip()-0.0001)<1e-15 && RiskUnitText()=="per pip (0.00010)" && RiskMoveText(-0.0021)=="-21.0 pips");
    _Symbol="US100";_Digits=2;_Point=0.01;g_rconv_key="";RiskRefreshValue();
    CHECK(std::fabs(g_rval.contract-1)<1e-9 && std::fabs(g_rval.tick-10)<1e-9);
    CHECK(FPValueDecide(0,g_rval.calib,g_rval.contract,g_rval.tick,v,dis)==0 && dis);                  // blocked
    CHECK(!g_rsym.fx && RiskUnitText()=="per 1.0 move" && RiskMoveText(25.5)=="+25.50");
    // On the chart: no size, and the reason.
    RiskReset();g_risk.active=true;g_risk.market=true;g_risk.stop=17980;g_risk.ntp=1;g_risk.tp_r[0]=2;g_risk.tp_fixed[0]=true;
    RiskComputeWith(g_rcfg);
    CHECK(g_rview.side==1 && g_rview.lots==0 && g_rview.flag==-1 && g_rview.why.find("disagree")!=string::npos && RiskEntryText().find("no size")!=string::npos);
    // Your own value sizes it: 21 points at 1 USD, 1% of 10,000 -> 4.76 lots.
    FPRSymSet(g_rcfg,"US100",0,1.0);RiskComputeWith(g_rcfg);
    CHECK(g_rval.source==1 && std::fabs(g_rview.lots-4.76)<1e-12 && std::fabs(g_rview.tp[0]-18043)<1e-9);
    FPRSymSet(g_rcfg,"US100",0,0);
    _Symbol="DE40";_Digits=1;_Point=0.1;g_rconv_key="";RiskRefreshValue();
    CHECK(std::fabs(g_rval.contract-1.1)<1e-9 && std::fabs(g_rval.tick-1.1)<1e-9 && !g_rsym.fx);      // EUR profit at the EURUSD bid
    AddSym("EURUSD.c","EUR","USD",SYMBOL_CALC_MODE_CFD,1.1,1.1001,5,0.00001,1.0,100000,true);   // forex set up as a CFD
    _Symbol="EURUSD.c";_Digits=5;_Point=0.00001;RiskRefreshValue();CHECK(g_rsym.fx && std::fabs(g_rval.contract-100000)<1e-6);
    _Symbol="USDJPY";_Digits=3;_Point=0.001;g_rconv_key="";RiskRefreshValue();
    CHECK(std::fabs(g_rval.contract-100000/150.01)<1e-6 && RiskUnitText()=="per pip (0.010)");         // JPY to USD: 1 / the USDJPY ask
    // A GBP account: USD profit converted with GBPUSD, found outside Market Watch and added to it.
    g_acc_ccy="GBP";_Symbol="US100";_Digits=2;_Point=0.01;g_rconv_key="";g_selects=0;RiskRefreshValue();
    CHECK(std::fabs(g_rval.contract-1/1.2501)<1e-9 && g_selects==1 && g_syms["GBPUSD"].watch);
    g_acc_ccy="USD";
    // The calibration: per server, kept in the profit currency, converted at today's rate.
    MQLArr<FPCalib> list;ArrayResize(list,2);
    list[0].symbol="US100";list[0].profit_ccy="USD";list[0].account_ccy="USD";list[0].value_profit=1;list[0].value_account=1;
    list[0].contract=1;list[0].tick_size=0.01;list[0].tick_value=0.1;list[0].time=1000;
    list[1]=list[0];list[1].symbol="DE40";list[1].profit_ccy="EUR";list[1].value_profit=1;list[1].value_account=1.05;
    CHECK(FPCFile()=="FibonacciPro\\Test-Server.calib" && FPCSave(FPCFile(),list,2));
    g_rconv_key="";RiskLoadCalibration(true);RiskRefreshValue();
    CHECK(g_rcal_found && std::fabs(g_rval.calib-1)<1e-12);
    CHECK(FPValueDecide(0,g_rval.calib,g_rval.contract,g_rval.tick,v,dis)==2 && v==1);                 // sizes despite the bad tick value
    RiskComputeWith(g_rcfg);CHECK(g_rval.source==2 && std::fabs(g_rview.lots-4.76)<1e-12);
    _Symbol="DE40";_Digits=1;_Point=0.1;g_rconv_key="";RiskLoadCalibration(true);RiskRefreshValue();
    CHECK(std::fabs(g_rval.calib-1.1)<1e-9);                                                           // 1 EUR at today's 1.10, not 1.05 then
    g_syms["DE40"].contract=10;RiskRefreshValue();
    CHECK(g_rval.calib==0 && g_rval.calib_stale);                                                      // contract changed: run the script again
    g_syms["DE40"].contract=1;
    // Without a rate to convert, the account-currency value of the calibration is used.
    for(string gone:{"EURUSD","EURUSD.c"}){g_syms.erase(gone);g_watch.erase(std::find(g_watch.begin(),g_watch.end(),gone));g_all.erase(std::find(g_all.begin(),g_all.end(),gone));}
    g_rconv_key="";
    RiskRefreshValue();CHECK(std::fabs(g_rval.calib-1.05)<1e-9 && g_rval.contract==0);
    g_disk.erase(FPCFile());RiskReset();
    _Symbol=sym0;_Digits=dig0;_Point=pt0;
   }
   // ---- the measurement: press at the market, drag to the stop, release
   {
    ClearMarket();g_acc_ccy="USD";g_server="Test-Server";g_login=1234;g_balance=10000;g_equity=10000;
    AddSym("EURUSD","EUR","USD",SYMBOL_CALC_MODE_FOREX,1.10000,1.10010,5,0.00001,1.0,100000,true);
    g_disk.erase(FPCFile());
    g_zact.enabled=false;g_zcfg.enabled=false;
    g_count=0;g_selected=-1;g_editor=false;g_list=false;g_zeditor=false;g_reditor=false;g_popup=0;g_owner=true;g_hidden=false;g_armed=false;g_drag=0;
    g_rstore="mem.risk";g_disk.erase("mem.risk");LoadRisk();CHECK(!g_rstore_found && g_rcfg.mode==1 && !g_risk.armed);
    // The first use opens the Risk window, so the risk per trade is checked first.
    RiskArm();CHECK(g_risk.armed && g_reditor);
    RiskPanelClick("Cancel");RiskClear();RiskArm();CHECK(g_risk.armed && !g_reditor);       // only once per session
    OpenRisk();g_redit.mode=0;g_redit.amount=100;CHECK(ApplyRisk(true) && !g_reditor && g_rstore_found && g_rcfg.mode==0 && FileIsExist("mem.risk",0));
    g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("K.Market"))>=0 && RegFind(UIS("K.Add"))>=0 && RegFind(UIS("K.R"))>=0 && RegFind(UIS("T.Risk"))>=0);
    CHECK(g_texts[UIS("K.Risk")]=="Risk 100.00 USD" && HitUI(g_toolbar_x+U(20),RiskBarY()+U(5)));
    Status("hello");UpdateStatusObjects(GetTickCount64());
    {int si=RegFind(UIS("T.StatusBG"));CHECK(si>=0 && g_reg[si].y==RiskBarY()+U(26));}    // the status line moves below the bar
    // The crosshair: the pointer is the stop, the size is shown before pressing.
    g_mouse_in=true;g_mouse_x=600;g_mouse_y=306;RiskPrepare();
    CHECK(!g_risk.active && g_rview.side==1 && std::fabs(g_rview.lots-0.47)<1e-12);
    g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    CHECK(RowPieces(306,0,999)>20);                                                         // the dotted crosshair line
    // Press near the market, drag to 1.09800 (y 306), release.
    int x0=300,yst=306;
    BeginMouse(x0,300);CHECK(g_risk.active && g_rdrag==1);
    MoveMouse(x0+40,yst);EndMouse(x0+40,yst);
    CHECK(!g_risk.armed && g_risk.active && g_rdrag==0 && std::fabs(g_risk.stop-1.098)<1e-9);
    RiskPrepare();
    CHECK(g_rview.side==1 && g_rview.entry==1.1001 && std::fabs(g_rview.dist-0.0021)<1e-9);
    CHECK(std::fabs(g_rview.lots-0.47)<1e-12 && g_rview.flag==0 && std::fabs(g_rview.actual-98.7)<1e-6);  // 100 / 210 per lot, rounded down
    CHECK(g_rview.ntp==1 && std::fabs(g_rview.tp[0]-1.1043)<1e-9);                        // 2R
    CHECK(RiskEntryText()=="BUY 0.47 lots at market 1.10010");
    CHECK(RiskStopText()=="SL 1.09800  -21.0 pips  -98.70 USD (0.99%)");
    CHECK(RiskTargetText(1,0)=="TP1  2R  1.10430  +42.0 pips  +197.40 USD");
    // Drawn (1.71.01): entry, stop and target lines with their numbers written on them, no boxes and
    // (by default) no shading.
    g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    auto line_at=[&](int y,color col){for(auto& q:g_rects)if(!q.fill && q.y0<=y && y<=q.y1 && q.x1-q.x0>100 && (q.c&0xFFFFFF)==(uint)(col&0xFFFFFF))return true;return false;};
    {int dashes=0;for(auto& q:g_rects)if(!q.fill && q.y0<=g_rgye && g_rgye<=q.y1 && (q.c&0xFFFFFF)==(uint)(FPR_ENTRY&0xFFFFFF))dashes++;
     CHECK(line_at(306,FPR_LOSS) && line_at(287,FPR_PROFIT) && dashes>20 && !g_rcfg.shade);}                     // a market entry: dashed, blue
    CHECK(FillAt(x0+100,303)==0 && FillAt(x0+100,293)==0);
    {bool boxes=false;for(auto& q:g_rects)if(!q.fill && (q.c>>24)==235)boxes=true;CHECK(!boxes);}
    {int th=14,e=-1,st=-1,tp=-1;
     for(int i=0;i<g_rtag_n;i++){if(g_rtags[i].text.rfind("BUY",0)==0)e=i;if(g_rtags[i].text.rfind("SL ",0)==0)st=i;if(g_rtags[i].text.rfind("TP1 ",0)==0)tp=i;}
     CHECK(e>=0 && st>=0 && tp>=0);
     if(e>=0 && st>=0 && tp>=0)
       CHECK(g_rtags[st].pos>g_rtags[st].y && g_rtags[e].pos>g_rtags[e].y && g_rtags[tp].pos+th<=g_rtags[tp].y   // a long: stop and entry below, target above
             && g_rtags[e].ink==FPR_ENTRY && g_rtags[st].ink==FPR_LOSS && g_rtags[tp].ink==FPR_PROFIT);}
    // With shading switched on: red and green areas behind the candles, from the press to the right.
    g_rcfg.shade=true;
    g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    uint red=FillAt(x0+100,303),green=FillAt(x0+100,293);
    CHECK((red>>24)==41 && Near(red,RefARGB(FPR_LOSS,41)) && (green>>24)==33 && Near(green,RefARGB(FPR_PROFIT,33)));
    CHECK(FillAt(x0-20,303)==0);
    RiskGeometry();CHECK(RiskHit(x0+200,g_rgye)==0);                                       // a market entry is not draggable
    // The market moves: the entry follows the ask and the size follows the distance.
    g_syms["EURUSD"].bid=1.1001;g_syms["EURUSD"].ask=1.1002;g_dirty=false;g_rtick=GetTickCount64();
    RiskTick(GetTickCount64());CHECK(g_dirty);
    RiskPrepare();CHECK(g_rview.entry==1.1002 && std::fabs(g_rview.lots-0.45)<1e-12);      // 100 / 220
    // Drag the stop to 1.09900 (y 303): 100 / 120 -> 0.83 lots.
    BeginMouse(x0+200,306);CHECK(g_rdrag==1);MoveMouse(x0+200,303);EndMouse(x0+200,303);
    CHECK(std::fabs(g_risk.stop-1.099)<1e-9);RiskPrepare();CHECK(std::fabs(g_rview.lots-0.83)<1e-12);
    BeginMouse(x0+200,305);EndMouse(x0+200,305);CHECK(std::fabs(g_risk.stop-1.099)<1e-9);   // a plain click moves nothing
    // +TP adds the R multiples typed on the bar; repeats are refused; a bad list adds nothing.
    g_ui_dirty=true;BuildUI();
    ObjectSetString(0,UIS("K.R"),OBJPROP_TEXT,"3 4");Click(UIS("K.Add"));
    CHECK(g_risk.ntp==3 && g_risk.tp_r[1]==3 && g_risk.tp_r[2]==4 && g_rcfg.add_r=="3 4");
    Click(UIS("K.Add"));CHECK(g_risk.ntp==3);
    ObjectSetString(0,UIS("K.R"),OBJPROP_TEXT,"x");Click(UIS("K.Add"));CHECK(g_risk.ntp==3 && g_rcfg.add_r=="3 4");
    {FPRiskConfig saved;FPRDefaults(saved);CHECK(FPRReadFile("mem.risk",saved) && saved.add_r=="3 4");}
    // The green area reaches the farthest target; targets are numbered from the nearest.
    g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    CHECK(Near(FillAt(x0+100,287),RefARGB(FPR_PROFIT,33)));
    {string t1="",t3="";for(int i=0;i<g_rtag_n;i++){if(g_rtags[i].text.rfind("TP1 ",0)==0)t1=g_rtags[i].text;if(g_rtags[i].text.rfind("TP3 ",0)==0)t3=g_rtags[i].text;}
     CHECK(t1.find("  2R  ")!=string::npos && t3.find("  4R  ")!=string::npos);}
    // -TP removes the farthest target.
    RiskPrepare();Click(UIS("K.Del"));CHECK(g_risk.ntp==2 && g_risk.tp_r[1]==3);
    // A dragged target holds its price; the others still follow the stop.
    RiskPrepare();RiskGeometry();int ty=g_rgty[1];
    BeginMouse(x0+200,ty);CHECK(g_rdrag==11);MoveMouse(x0+200,ty-30);EndMouse(x0+200,ty-30);
    CHECK(!g_risk.tp_fixed[1] && std::fabs(g_risk.tp[1]-(1.2-(ty-30)/3000.0))<1e-5);
    double held=g_risk.tp[1],two=g_rview.tp[0];
    BeginMouse(x0+200,303);MoveMouse(x0+200,309);EndMouse(x0+200,309);RiskPrepare();
    CHECK(g_rview.tp[1]==held && g_rview.tp[0]!=two && std::fabs(g_rview.tp[0]-(g_rview.entry+2*g_rview.dist))<1e-9);
    // Esc while dragging puts the line back.
    double stop_before=g_risk.stop;BeginMouse(x0+200,309);MoveMouse(x0+200,330);
    {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}
    CHECK(g_rdrag==0 && g_risk.stop==stop_before && g_risk.active);
    // Double-click a target line to remove it.
    RiskPrepare();RiskGeometry();ty=g_rgty[0];g_rlast_down=0;
    BeginMouse(x0+200,ty);EndMouse(x0+200,ty);g_fake_ticks+=100;BeginMouse(x0+200,ty);EndMouse(x0+200,ty);
    CHECK(g_risk.ntp==1 && !g_risk.tp_fixed[0]);
    // With New Fib armed, a press on a risk line starts the Fib instead.
    Arm();CHECK(g_armed && g_risk.active);
    RiskGeometry();{double keep_stop=g_risk.stop;BeginMouse(x0+200,g_rgys);CHECK(g_drag==1 && g_rdrag==0 && g_risk.stop==keep_stop);}
    CancelDrag();CHECK(!g_armed && g_count==0 && g_risk.active);
    // A press away from the box lines is not the risk tool's.
    CHECK(!RiskPress(x0+200,100) && !RiskPress(x0-50,309));
    // To a price of your own: the entry stays where the market is.
    RiskPrepare();double at=g_rview.entry;RiskSetMarket(false);CHECK(!g_risk.market && g_risk.entry==at && at==1.1002);
    RiskSetMarket(true);
    // Esc removes the measurement.
    {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}
    CHECK(!g_risk.active && !g_risk.armed);
    // A price of your own: press at the entry, drag to the stop.
    RiskArm();g_ui_dirty=true;BuildUI();Click(UIS("K.Limit"));CHECK(!g_risk.market && g_rcfg.entry==1 && g_risk.armed);
    {FPRiskConfig saved;FPRDefaults(saved);CHECK(FPRReadFile("mem.risk",saved) && saved.entry==1);}   // remembered for next time
    int ye=315,ysl=321;   // 1.09500 and 1.09300
    BeginMouse(x0,ye);MoveMouse(x0,ysl);EndMouse(x0,ysl);
    CHECK(!g_risk.armed && g_risk.active && g_risk.entry==1.095 && std::fabs(g_risk.stop-1.093)<1e-9);
    RiskPrepare();CHECK(g_rview.side==1 && std::fabs(g_rview.lots-0.5)<1e-12 && RiskEntryText()=="BUY LIMIT 0.50 lots @ 1.09500");
    RiskGeometry();BeginMouse(x0+200,g_rgye);CHECK(g_rdrag==2);
    MoveMouse(x0+200,g_rgye-6);EndMouse(x0+200,g_rgye-6);CHECK(std::fabs(g_risk.entry-1.097)<1e-9);
    // ...or click the entry, then click the stop (it follows the pointer in between).
    RiskArm();CHECK(!g_risk.market && !g_risk.active);
    g_prev_down=false;BeginMouse(x0,ye);EndMouse(x0,ye);CHECK(g_risk.armed && g_risk.active && g_risk.stage==1 && g_status.find("Now click your stop")!=string::npos);
    HandlePointer(x0+50,ysl+3,false);CHECK(std::fabs(g_risk.stop-(1.2-(ysl+3)/3000.0))<1e-5);
    BeginMouse(x0+50,ysl);EndMouse(x0+50,ysl);CHECK(!g_risk.armed && std::fabs(g_risk.stop-1.093)<1e-9);
    // A sell above the market is a SELL LIMIT; at market the stop must be outside the spread.
    RiskArm();BeginMouse(x0,282);MoveMouse(x0,276);EndMouse(x0,276);RiskPrepare();          // 1.10600 -> 1.10800
    CHECK(g_rview.side==-1 && RiskEntryText().rfind("SELL LIMIT",0)==0);
    RiskSetMarket(true);RiskPrepare();CHECK(g_risk.market && g_rview.side==-1 && g_rview.entry==1.1001);
    // A risk too small for the minimum volume: no size, and what the minimum would lose.
    g_syms["EURUSD"].vmin=1.0;RiskRefreshValue();RiskPrepare();
    CHECK(g_rview.flag==1 && g_rview.lots==0 && RiskEntryText()=="SELL at market 1.10010: below 1.00 lot (1.00 loses 790.00 USD)");   // 79 pips
    g_syms["EURUSD"].vmin=0.01;RiskRefreshValue();
    g_syms["EURUSD"].bid=1.1000;g_syms["EURUSD"].ask=1.1010;
    RiskArm();BeginMouse(x0,299);EndMouse(x0,299);CHECK(g_risk.armed && !g_risk.active);  // inside the spread: try again
    // The toolbar button toggles a measurement being made; so does the shortcut.
    g_ui_dirty=true;BuildUI();Click(UIS("T.Risk"));CHECK(!g_risk.armed);Click(UIS("T.Risk"));CHECK(g_risk.armed);
    g_risk_ctrl=false;g_risk_shift=false;g_risk_key_held=false;
    {long lp='R';double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(!g_risk.armed);OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(!g_risk.armed);
     OnChartEvent(CHARTEVENT_KEYUP,lp,dp,sp);OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(g_risk.armed);OnChartEvent(CHARTEVENT_KEYUP,lp,dp,sp);}
    g_risk_ctrl=true;g_risk_shift=true;
    // New Fib drops a measurement being made.
    Arm();CHECK(g_armed && !g_risk.armed);CancelDrag();
    // ---- the Risk window: modes, commission, targets, your own value (per pip on forex)
    RiskArm();OpenRisk();CHECK(g_reditor);g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("W.Mode0"))>=0 && RegFind(UIS("W.Amount"))>=0 && RegFind(UIS("W.Value"))>=0 && RegFind(UIS("W.OK"))>=0 && RegFind(UIS("K.Risk"))>=0);
    CHECK(HitUI(g_panel_x+U(20),g_panel_y+U(300)) && g_texts[UIS("W.Used")].find("contract size and tick value agree")!=string::npos);
    RiskPanelClick("Mode1");CHECK(g_redit.mode==1);g_ui_dirty=true;BuildUI();
    ObjectSetString(0,UIS("W.Percent"),OBJPROP_TEXT,"0.5");ObjectSetString(0,UIS("W.Comm"),OBJPROP_TEXT,"7");
    ObjectSetString(0,UIS("W.Targets"),OBJPROP_TEXT,"3 1");ObjectSetString(0,UIS("W.Value"),OBJPROP_TEXT,"10");   // 10 USD per pip
    CHECK(HarvestRiskEdits() && g_redit.percent==0.5 && FPRCommission(g_redit,"EURUSD")==7 && g_redit.targets=="1 3");
    CHECK(std::fabs(FPRManual(g_redit,"EURUSD")-100000)<1e-6);
    ObjectSetString(0,UIS("W.Percent"),OBJPROP_TEXT,"150");CHECK(!HarvestRiskEdits() && g_redit.percent==0.5);
    g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("W.Percent")]=="0.5" && g_texts[UIS("W.Used")].find("your own value")!=string::npos);
    // The chart previews the window: 0.5% of 10,000 = 50, 20 pips + 7 commission = 207 per lot -> 0.24.
    BeginMouse(700,300);MoveMouse(700,303);EndMouse(700,303);RiskPrepare();
    CHECK(!g_risk.armed && std::fabs(g_rview.dist-0.002)<1e-9 && std::fabs(g_rview.lots-0.24)<1e-12 && std::fabs(g_rview.actual-49.68)<1e-6);
    CHECK(g_rview.ntp==2 && std::fabs(g_rview.tp_r[0]-1)<1e-12);                          // the window's targets: 1R and 3R
    CHECK(RiskStopText()=="SL 1.09900  -20.0 pips  -49.68 USD (0.50%)" && RiskTargetText(1,0)=="TP1  1R  1.10300  +20.0 pips  +46.32 USD");
    RiskPanelClick("UseTick");CHECK(std::fabs(FPRManual(g_redit,"EURUSD")-100000)<1e-6);
    RiskPanelClick("ClearValue");CHECK(FPRManual(g_redit,"EURUSD")==0 && FPRCommission(g_redit,"EURUSD")==7);
    RiskPanelClick("Cancel");CHECK(!g_reditor && g_rcfg.mode==0);
    RiskPrepare();CHECK(std::fabs(g_rview.lots-0.5)<1e-12);                               // back to 100 USD, no commission
    // OK keeps it, for every chart of this account.
    OpenRisk();RiskPanelClick("Mode1");g_ui_dirty=true;BuildUI();
    ObjectSetString(0,UIS("W.Percent"),OBJPROP_TEXT,"0.5");ObjectSetString(0,UIS("W.Comm"),OBJPROP_TEXT,"7");
    RiskPanelClick("OK");CHECK(!g_reditor && g_rcfg.mode==1 && g_rcfg.percent==0.5 && FPRCommission(g_rcfg,"EURUSD")==7);
    {FPRiskConfig back;FPRDefaults(back);CHECK(FPRReadFile("mem.risk",back) && back.mode==1 && back.percent==0.5 && FPRCommission(back,"EURUSD")==7);}
    // One window at a time; Esc closes the innermost thing first.
    g_count=1;MakeFib(g_sets[0],90,"Fib",false,PERIOD_H1);g_selected=0;
    OpenRisk();OpenEditor();CHECK(!g_editor && g_reditor);OpenZones();CHECK(!g_zeditor);CloseRisk();
    RiskArm();OpenZones();CHECK(g_zeditor && g_risk.armed);
    {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(!g_risk.armed && g_zeditor);
     OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(!g_zeditor);}
    g_count=0;g_selected=-1;RiskClear();g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("K.Market"))<0);   // the bar goes with the measurement
    g_zact.enabled=true;g_zcfg.enabled=true;
   }

   // ==== 1.67: price points
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    CHECK(g_zmode==1 && g_zgmt==2);
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;
    // ---- the default list: all 55 ICT price points in 30 rows; the sessions and NDOG switched on
    FPPointConfig pc;FPPDefaults(pc);
    CHECK(pc.count==30 && pc.enabled && pc.end_taken && pc.taken_show==0 && pc.week_open==0 && pc.days_back==10);
    {int levels=0;string on="";bool ok=true;
     for(int i=0;i<pc.count;i++)
       {
        int k=pc.rows[i].kind;
        levels+=k==FPPK_GAP?(pc.rows[i].sub==2?0:3):(k==FPPK_WINDOW?2:(k==FPPK_PERIOD?4:1));   // NWOG is the one addition
        if(pc.rows[i].enabled)on+=pc.rows[i].name+",";
        ok=ok && pc.rows[i].uid==(uint)(i+1) && (pc.rows[i].parts&~FPPAllowed(k))==0 && pc.rows[i].parts!=0;
       }
     CHECK(levels==55 && on=="NDOG,Asia,London,New York," && ok);}
    int org=FindRow(pc,"ORG"),ndog=FindRow(pc,"NDOG"),nwog=FindRow(pc,"NWOG"),asia=FindRow(pc,"Asia"),lon=FindRow(pc,"London"),nys=FindRow(pc,"New York");
    int mno=FindRow(pc,"Midnight open"),fvg=FindRow(pc,"NY FPFVG AM"),obam=FindRow(pc,"NY FPOB AM"),obpm=FindRow(pc,"NY FPOB PM");
    int day=FindRow(pc,"Day"),week=FindRow(pc,"Week"),month=FindRow(pc,"Month");
    CHECK(org==0 && ndog==1 && nwog==2 && asia==24 && lon==25 && nys==26 && mno==8 && fvg==18 && obam==19 && obpm==23 && day==27 && week==28 && month==29);
    CHECK(FPPPartName(pc.rows[lon],0)=="LNH" && FPPPartName(pc.rows[lon],1)=="LNL" && FPPPartName(pc.rows[lon],2)=="LN CE");
    CHECK(FPPPartName(pc.rows[day],0)=="HOD" && FPPPartName(pc.rows[day],4)=="OOD" && FPPPartName(pc.rows[week],5)=="COW" && FPPPartName(pc.rows[month],1)=="LOM");
    CHECK(FPPPartName(pc.rows[ndog],4)=="NDOG open" && FPPPartName(pc.rows[ndog],5)=="NDOG close" && FPPPartName(pc.rows[mno],4)=="MNO");
    CHECK(FPPPartName(pc.rows[fvg],0)=="NY FPFVG AM top" && FPPPartName(pc.rows[fvg],3)=="NY FPFVG AM" && FPPPartName(pc.rows[fvg],2)=="NY FPFVG AM CE");
    CHECK(pc.rows[asia].start==1140 && pc.rows[asia].end==240 && pc.rows[asia].ink==clrMediumPurple && pc.rows[ndog].ink==clrHotPink && pc.rows[obpm].start==810);

    // ---- settings file: verified on save; damaged or impossible files refused
    CHECK(FPPWriteFile("t.points",pc));
    {FPPointConfig r;CHECK(FPPReadFile("t.points",r) && r.count==30 && r.rows[ndog].name=="NDOG" && r.rows[ndog].enabled && r.rows[ndog].uid==2 && r.week_open==0 && r.end_taken && r.group_tf[5]==19);}
    {FPPointConfig bad=pc;bad.rows[asia].parts|=FPPP_O;CHECK(!FPPWriteFile("bad.points",bad));}    // a part a window does not have
    {FPPointConfig bad=pc;bad.rows[5].uid=bad.rows[4].uid;CHECK(!FPPWriteFile("bad.points",bad));} // two rows, one identity
    {FPPointConfig bad=pc;bad.weeks_back=27;CHECK(!FPPWriteFile("bad.points",bad));}
    g_disk["long.points"]=g_disk["t.points"]+"x";{FPPointConfig r;CHECK(!FPPReadFile("long.points",r));}
    g_disk["cut.points"]=g_disk["t.points"].substr(0,200);{FPPointConfig r;r.count=-5;CHECK(!FPPReadFile("cut.points",r) && r.count==-5);}

    // ---- windows on the broker's clock
    long dfri=FPDaysFromCivil(2026,11,13),dmon=dfri+3,dtue=dfri+4;
    datetime ts=0,te=0;
    CHECK(FPPWindow(pc.rows[asia],dtue,0,1,2,ts,te) && ts==SV(2026,11,16,19,0) && te==SV(2026,11,17,4,0));
    CHECK(FPPWindow(pc.rows[ndog],dtue,0,1,2,ts,te) && ts==SV(2026,11,16,16,59) && te==SV(2026,11,16,17,0));
    CHECK(!FPPWindow(pc.rows[ndog],dmon,0,1,2,ts,te));                                          // Monday's gap is the NWOG
    CHECK(FPPWindow(pc.rows[org],dmon,0,1,2,ts,te) && ts==SV(2026,11,13,16,14) && te==SV(2026,11,16,9,30));
    CHECK(FPPWindow(pc.rows[nwog],dmon,0,1,2,ts,te) && ts==SV(2026,11,13,16,59) && te==SV(2026,11,15,0,0));
    CHECK(FPPWindow(pc.rows[nwog],dmon,1,1,2,ts,te) && te==(datetime)(dmon*86400));             // Monday 00:00, server clock
    CHECK(FPPWindow(pc.rows[day],dtue,0,1,2,ts,te) && ts==SV(2026,11,16,17,0) && te==SV(2026,11,17,17,0));
    CHECK(FPPWindow(pc.rows[week],dmon,0,1,2,ts,te) && ts==SV(2026,11,15,0,0) && te==SV(2026,11,20,17,0));
    CHECK(FPPWindow(pc.rows[week],dmon,1,1,2,ts,te) && ts==(datetime)(dmon*86400) && te==SV(2026,11,20,17,0));
    CHECK(FPPWindow(pc.rows[month],2026*12+10,0,1,2,ts,te) && ts==SV(2026,10,31,17,0) && te==SV(2026,11,30,17,0));
    CHECK(FPPWindow(pc.rows[fvg],dtue,0,1,2,ts,te) && ts==SV(2026,11,17,9,30) && te==SV(2026,11,17,10,0));
    // GMT+2 with EU daylight saving in the week the clocks disagree: London starts an hour earlier on it.
    CHECK(FPPWindow(pc.rows[lon],FPDaysFromCivil(2026,10,27),0,3,2,ts,te) && ts==(datetime)NY(2026,10,27,9,0));
    CHECK(FPPWindow(pc.rows[lon],dtue,0,3,2,ts,te) && ts==(datetime)NY(2026,11,17,10,0));
    // GMT+0: the week's open is searched from Sunday 00:00 New York, or from Monday 00:00 on the server.
    CHECK(FPPWindow(pc.rows[nwog],dmon,0,2,0,ts,te) && te==(datetime)NY(2026,11,15,5,0));
    CHECK(FPPWindow(pc.rows[nwog],dmon,1,2,0,ts,te) && te==(datetime)(dmon*86400));
    CHECK(FPPWeekOf(dtue)==dmon && FPPWeekOf(dfri+1)==dmon-7 && FPPWeekOf(dfri+2)==dmon-7 && FPPMonthOf(dtue)==2026*12+10);

    // ---- occurrences: trading days back (weekends skipped), weeks and months back
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);
    g_pcfg=pc;g_pcfg.days_back=3;g_pcfg.weeks_back=2;g_pcfg.months_back=3;
    for(int i=0;i<g_pcfg.count;i++)g_pcfg.rows[i].enabled=true;
    g_pact=g_pcfg;g_peditor=false;PPBuild();
    CHECK(OccCount(lon)==3 && OccOf(lon,dtue)>=0 && OccOf(lon,dmon)>=0 && OccOf(lon,dfri)>=0);
    CHECK(OccCount(ndog)==2 && OccOf(ndog,dmon)<0 && OccCount(nwog)==2 && OccOf(nwog,dmon)>=0 && OccOf(nwog,dmon-7)>=0);
    CHECK(OccCount(week)==2 && OccCount(month)==3 && OccOf(month,2026*12+10)>=0 && OccOf(month,2026*12+8)>=0 && OccCount(day)==3);
    {bool future=false;for(int i=0;i<g_pocc_n;i++)if(g_pocc[i].future)future=true;CHECK(!future);}
    g_pact.rows[lon].sample=1;PPBuild();CHECK(OccCount(lon)==2 && OccOf(lon,dmon)>=0 && OccOf(lon,dmon-7)>=0);   // Mondays only
    g_pact.rows[lon].sample=0;PPBuild();

    // ---- prices from M1 (H1 for periods, refined to the minute)
    for(int i=0;i<g_pocc_n;i++)PPRead(i,g_test_now);
    int a=OccOf(asia,dtue),l=OccOf(lon,dtue),ny=OccOf(nys,dtue),nd=OccOf(ndog,dtue),og=OccOf(org,dtue),om=OccOf(org,dmon),nw=OccOf(nwog,dmon);
    int mo=OccOf(mno,dtue),fv=OccOf(fvg,dtue),oa=OccOf(obam,dtue),op=OccOf(obpm,dtue),dt=OccOf(day,dtue),dm=OccOf(day,dmon),wk=OccOf(week,dmon),lf=OccOf(lon,dfri);
    CHECK(g_pocc[a].state==1 && g_pocc[a].hi==1.1001 && g_pocc[a].th==SV(2026,11,16,19,0) && g_pocc[a].lo==1.0999 && g_pocc[a].formed==SV(2026,11,17,4,0));
    CHECK(g_pocc[l].state==1 && !g_pocc[l].live && g_pocc[l].hi==1.1050 && g_pocc[l].th==SV(2026,11,17,5,12) && g_pocc[l].lo==1.0950 && g_pocc[l].tl==SV(2026,11,17,9,47));
    CHECK(g_pocc[ny].state==1 && g_pocc[ny].live && g_pocc[ny].hi==1.1051 && g_pocc[ny].th==SV(2026,11,17,13,5));          // live: so far
    CHECK(g_pocc[nd].state==1 && g_pocc[nd].cl==1.1 && g_pocc[nd].tc==SV(2026,11,16,16,59) && g_pocc[nd].op==1.1010 && g_pocc[nd].to==SV(2026,11,16,18,0) && g_pocc[nd].dir==1);
    CHECK(g_pocc[OccOf(ndog,dfri)].state==2);                                                                       // no Thursday close in the data
    CHECK(g_pocc[og].dir==1 && g_pocc[og].op==1.1020 && g_pocc[og].tc==SV(2026,11,16,16,14) && g_pocc[om].tc==SV(2026,11,13,16,14) && g_pocc[om].dir==0);
    CHECK(g_pocc[nw].dir==-1 && g_pocc[nw].cl==1.1 && g_pocc[nw].tc==SV(2026,11,13,16,59) && g_pocc[nw].op==1.0990 && g_pocc[nw].to==SV(2026,11,15,18,0));
    CHECK(g_pocc[mo].op==1.1 && g_pocc[mo].to==SV(2026,11,17,0,0));
    CHECK(g_pocc[fv].state==1 && g_pocc[fv].dir==-1 && g_pocc[fv].hi==1.1018 && g_pocc[fv].lo==1.1001 && g_pocc[fv].th==SV(2026,11,17,9,30) && g_pocc[fv].formed==SV(2026,11,17,9,33));
    CHECK(g_pocc[oa].state==2);                                                                                     // no break of structure in the window
    CHECK(g_pocc[op].state==1 && g_pocc[op].dir==1 && g_pocc[op].hi==1.1001 && g_pocc[op].lo==1.0998 && g_pocc[op].th==SV(2026,11,17,13,39) && g_pocc[op].formed==SV(2026,11,17,13,42));
    CHECK(g_pocc[dt].live && g_pocc[dt].hi==1.1051 && g_pocc[dt].th==SV(2026,11,17,13,5) && g_pocc[dt].op==1.1010 && g_pocc[dt].to==SV(2026,11,16,18,0));
    CHECK(!g_pocc[dm].live && g_pocc[dm].hi==1.1030 && g_pocc[dm].th==SV(2026,11,16,10,23) && g_pocc[dm].lo==1.0988 && g_pocc[dm].tl==SV(2026,11,15,18,0) && g_pocc[dm].cl==1.1);
    CHECK(g_pocc[wk].live && g_pocc[wk].op==1.0990 && g_pocc[wk].hi==1.1051 && g_pocc[wk].lo==1.0950);
    CHECK(g_pocc[OccOf(month,2026*12+9)].state==2);

    // ---- taken: the first candle after a level formed that trades through it
    PPScanAll(g_test_now);
    CHECK(g_pocc[a].tk[0]==SV(2026,11,17,5,12) && g_pocc[a].tk[1]==SV(2026,11,17,9,47) && g_pocc[a].tk[2]==SV(2026,11,17,4,0));
    CHECK(g_pocc[l].tk[0]==SV(2026,11,17,13,5) && g_pocc[l].tk[1]==0 && g_pocc[l].tk[2]==SV(2026,11,17,12,0));    // 12:30 only touched it
    CHECK(g_pocc[ny].tk[0]==0 && g_pocc[ny].scan_to==0);                                                           // live: nothing taken yet
    CHECK(g_pocc[nd].tk[2]==SV(2026,11,16,18,1) && g_pocc[nd].tk[5]==SV(2026,11,16,18,2) && g_pocc[nd].tk[3]==g_pocc[nd].tk[5]);   // CE, then filled
    CHECK(g_pocc[nd].tk[4]==SV(2026,11,17,5,12));                                                                  // the open: once price came back
    CHECK(g_pocc[og].tk[5]==SV(2026,11,17,9,31) && g_pocc[og].tk[2]==SV(2026,11,17,9,31) && g_pocc[og].tk[4]==SV(2026,11,17,12,30));
    CHECK(g_pocc[nw].tk[5]==SV(2026,11,15,18,1) && g_pocc[nw].tk[2]==SV(2026,11,15,18,1) && g_pocc[nw].tk[4]==SV(2026,11,17,9,47));
    CHECK(g_pocc[mo].tk[4]==SV(2026,11,17,9,31));
    CHECK(g_pocc[fv].tk[1]==SV(2026,11,17,9,33) && g_pocc[fv].tk[2]==SV(2026,11,17,12,30) && g_pocc[fv].tk[0]==SV(2026,11,17,12,30) && g_pocc[fv].tk[3]==g_pocc[fv].tk[0]);
    CHECK(g_pocc[op].tk[0]==SV(2026,11,17,13,42) && g_pocc[op].tk[1]==0 && g_pocc[op].tk[3]==0);                  // entered, not filled
    CHECK(g_pocc[dm].tk[0]==SV(2026,11,17,5,12) && g_pocc[dm].tk[1]==SV(2026,11,17,9,47) && g_pocc[dm].tk[5]==SV(2026,11,16,18,2) && g_pocc[dm].tk[2]==SV(2026,11,16,18,0) && g_pocc[dm].tk[4]==SV(2026,11,17,9,47));
    CHECK(g_pocc[lf].tk[0]==SV(2026,11,16,10,23) && g_pocc[lf].tk[1]==SV(2026,11,15,18,0) && g_pocc[lf].tk[2]==SV(2026,11,13,12,0));
    // Friday's close: minute candles across the weekend, so the Sunday open leaving it and coming back counts.
    CHECK(g_pocc[OccOf(day,dfri)].tk[5]==SV(2026,11,15,18,1));
    // Friday's NY AM opening range: three days on, hourly candles, each hit found again to the minute.
    {int orf=OccOf(FindRow(pc,"NY AM OR"),dfri);CHECK(orf>=0 && g_pocc[orf].tk[0]==SV(2026,11,16,10,23) && g_pocc[orf].tk[1]==SV(2026,11,15,18,0));}
    // The midnight open is the first candle at or after 00:00, never the one before.
    {std::vector<MqlRates> keep=g_bars;
     g_bars.erase(std::remove_if(g_bars.begin(),g_bars.end(),[](const MqlRates& b){return b.time>=SV(2026,11,17,0,0) && b.time<SV(2026,11,17,0,3);}),g_bars.end());
     PPSetBar(2026,11,17,0,3,1.1003,1.1004,1.1002,1.1003);
     g_pocc[mo].state=0;PPRead(mo,g_test_now);CHECK(g_pocc[mo].op==1.1003 && g_pocc[mo].to==SV(2026,11,17,0,3));
     g_bars=keep;g_pocc[mo].state=0;PPRead(mo,g_test_now);PPScanAll(g_test_now);CHECK(g_pocc[mo].op==1.1);}
    // The ORG close is its session day's own close: with Friday a holiday, Thursday's 16:14 candle, not Thursday's last.
    {std::vector<MqlRates> keep=g_bars;
     g_bars.clear();
     for(int m=0;m<60;m++){MqlRates r{};r.time=SV(2026,11,12,16,m);r.open=1.1;r.close=m==14?1.0977:1.1;r.high=1.1001;r.low=1.0970;g_bars.push_back(r);}
     for(const MqlRates& b:keep)if(b.time>=SV(2026,11,15,18,0))g_bars.push_back(b);
     g_pocc[om].state=0;PPRead(om,g_test_now);
     CHECK(g_pocc[om].state==1 && g_pocc[om].cl==1.0977 && g_pocc[om].tc==SV(2026,11,12,16,14));
     g_bars=keep;g_pocc[om].state=0;PPRead(om,g_test_now);CHECK(g_pocc[om].tc==SV(2026,11,13,16,14));}
    // A Friday close that Sunday's open leaves and comes back to within its first hour, with nothing else taken
    // in that hour: found because the first three days are read in minutes.
    {std::vector<MqlRates> keep=g_bars;
     PPSetBar(2026,11,13,9,0,1.1020,1.1020,1.0999,1.1);PPSetBar(2026,11,13,13,0,1.1,1.1100,1.0999,1.1);PPSetBar(2026,11,13,14,0,1.1,1.1001,1.0950,1.1);
     int df=OccOf(day,dfri);g_pocc[df].state=0;PPRead(df,g_test_now);PPScanAll(g_test_now);
     CHECK(g_pocc[df].hi==1.1100 && g_pocc[df].lo==1.0950 && g_pocc[df].op==1.1020 && g_pocc[df].tk[5]==SV(2026,11,15,18,1) && g_pocc[df].tk[0]==0 && g_pocc[df].tk[1]==0);
     CHECK(g_pocc[df].tk[4]==SV(2026,11,16,10,23));
     g_bars=keep;g_pocc[df].state=0;PPRead(df,g_test_now);PPScanAll(g_test_now);CHECK(g_pocc[df].tk[5]==SV(2026,11,15,18,1));}
    // New prices (a corrected candle) start the scan again.
    PPSetBar(2026,11,17,6,0,1.1,1.1055,1.0999,1.1);PPRead(l,g_test_now);
    CHECK(g_pocc[l].hi==1.1055 && g_pocc[l].tk[0]==0 && g_pocc[l].scan_to==0);
    PPSetBar(2026,11,17,6,0,1.1,1.1001,1.0999,1.1);g_pocc[l].state=0;PPRead(l,g_test_now);PPScanAll(g_test_now);CHECK(g_pocc[l].tk[0]==SV(2026,11,17,13,5));
    // A colour change keeps what was read; a new start time reads again.
    {datetime t0=g_pocc[l].tk[0];g_pact.rows[lon].ink=clrRed;PPBuild();int l2=OccOf(lon,dtue);
     CHECK(l2>=0 && g_pocc[l2].state==1 && g_pocc[l2].tk[0]==t0);
     g_pact.rows[lon].start=240;PPBuild();l2=OccOf(lon,dtue);CHECK(g_pocc[l2].state==0 && g_pocc[l2].ts==SV(2026,11,17,4,0));}
    // A changed week open moves the NWOG's open search: read again, not reused.
    {int w0=OccOf(nwog,dmon);CHECK(w0>=0 && g_pocc[w0].state==1);
     g_pact.week_open=1;PPBuild();int w1=OccOf(nwog,dmon);CHECK(w1>=0 && g_pocc[w1].state==0 && g_pocc[w1].te==(datetime)(dmon*86400));
     g_pact.week_open=0;PPBuild();}

    // ---- on the chart: lines end where price takes them; zones shaded; labels; arrows
    g_pcfg=pc;g_pcfg.days_back=3;g_pcfg.weeks_back=2;g_pcfg.rows[fvg].enabled=true;g_pact=g_pcfg;g_pocc_dirty=true;
    g_xy_t0=SV(2026,11,17,0,0);
    for(int f=0;f<40;f++){g_dirty=true;Render();}
    l=OccOf(lon,dtue);a=OccOf(asia,dtue);ny=OccOf(nys,dtue);fv=OccOf(fvg,dtue);nd=OccOf(ndog,dtue);
    CHECK(l>=0 && a>=0 && ny>=0 && fv>=0 && nd>=0);
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0==312 && g_ppline[k].x1==785 && g_ppline[k].y==285 && g_ppline[k].alpha==90 && g_ppline[k].style==STYLE_DASHDOTDOT && g_ppline[k].taken);}
    {int k=LineOf(l,1);CHECK(k>=0 && g_ppline[k].x0==587 && g_ppline[k].x1==999 && g_ppline[k].y==315 && g_ppline[k].alpha==255 && g_ppline[k].style==STYLE_DASHDOT && !g_ppline[k].taken);}
    CHECK(LineOf(l,2)<0);                                                                                           // CE is not one of London's parts
    {int k=LineOf(ny,0);CHECK(k>=0 && g_ppline[k].x0==785 && g_ppline[k].x1==999);}                              // live: to the right edge
    {int k=LineOf(nd,4);CHECK(k>=0 && g_ppline[k].x0==-360 && g_ppline[k].x1==312 && g_ppline[k].alpha==90 && g_ppline[k].style==STYLE_SOLID);}
    CHECK(LineOf(nd,5)<0);                                                                                          // taken off screen, left of the chart
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;
     CHECK(b>=0 && g_ppbox[b].zone && g_ppbox[b].x0==570 && g_ppbox[b].x1==750 && g_ppbox[b].y0==295 && g_ppbox[b].y1==300);
     bool found=false;
     for(int k=0;k<g_ppfill_n;k++)
        if(g_ppfill[k].x0==570 && g_ppfill[k].x1==750 && g_ppfill[k].kind==2 && std::fabs(g_ppfill[k].a0-0.14*0.4)<1e-9 && g_ppfill[k].ink==FPBlend(clrMediumSeaGreen,clrBlack,0.3))found=true;
     CHECK(found && g_ppfill_sig!=0);}                                                                              // filled: faint; an FVG a darker shade
    {g_rec=true;g_rects.clear();g_fill_sig=0;g_dirty=true;Render();g_rec=false;
     uint c=FillAt(660,297);CHECK(((c>>24)&255)>=13 && ((c>>24)&255)<=15);}                                       // on the background canvas
    {ulong before=g_fill_sig;g_pact.fill=false;g_dirty=true;Render();CHECK(g_fill_sig!=before && g_ppfill_n==0);g_pact.fill=true;g_dirty=true;Render();}  // redrawn when only they change
    g_pact.end_taken=false;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==999 && g_ppline[k].alpha==255 && !g_ppline[k].taken);}
    g_pact.end_taken=true;g_pact.rows[lon].ends=2;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==999);}          // this row runs on
    g_pact.rows[lon].ends=0;g_pact.taken_show=1;g_dirty=true;Render();CHECK(LineOf(l,0)<0 && LineOf(l,1)>=0);                           // hidden once taken
    g_pact.taken_show=2;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==785 && g_ppline[k].alpha==255);}          // kept as set
    g_pact.taken_show=0;g_pact.end_taken=false;g_pact.rows[lon].ends=1;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==785);}  // on its own
    g_pact.end_taken=true;g_pact.rows[lon].ends=0;
    // Labels: names at the line ends; per row or for all; merged at one price; stacked, never overlapping.
    g_dirty=true;Render();
    CHECK(LabelWith("LNH")>=0 && LabelWith("LNL")>=0 && LabelWith("NY FPFVG AM "+Glyph(0x25BC))>=0 && LabelWith("NY FPFVG AM CE")<0);
    {int k=LabelWith("LNH");CHECK(g_pplabel[k].x==785-18-4 && g_pplabel[k].y==285-14-1);}
    g_pact.label_mode=2;g_dirty=true;Render();CHECK(LabelWith("LNH 1.10500")>=0);
    g_pact.label_mode=1;g_dirty=true;Render();CHECK(LabelWith("LNH Tue 17")>=0);
    g_pact.label_mode=3;g_dirty=true;Render();CHECK(g_pplabel_n==0);
    g_pact.label_mode=0;g_pact.rows[lon].label=3;g_dirty=true;Render();CHECK(LabelWith("LNH 1.10500")>=0 && LabelWith("NYH 1.")<0);
    g_pact.rows[lon].label=0;
    g_pact.rows[lon].ends=2;g_dirty=true;Render();{int m=LabelWith("LNH / NYH");CHECK(m>=0 && LabelWith("NYH")==m);}
    g_pact.merge=false;g_dirty=true;Render();
    {int a1=LabelWith("LNH"),b1=LabelWith("NYH");CHECK(a1>=0 && b1>=0 && a1!=b1 && (g_pplabel[a1].y+14<=g_pplabel[b1].y || g_pplabel[b1].y+14<=g_pplabel[a1].y));
     bool clear=true;
     for(int p=0;p<g_pplabel_n;p++)for(int q=p+1;q<g_pplabel_n;q++)
       {
        if(g_pplabel[p].w==0 || g_pplabel[q].w==0)continue;
        bool xo=!(g_pplabel[p].x>g_pplabel[q].x+g_pplabel[q].w+2 || g_pplabel[q].x>g_pplabel[p].x+g_pplabel[p].w+2);
        bool yo=!(g_pplabel[p].y>=g_pplabel[q].y+g_pplabel[q].h || g_pplabel[q].y>=g_pplabel[p].y+g_pplabel[p].h);
        if(xo && yo)clear=false;
       }
     CHECK(clear);}
    g_pact.merge=true;g_pact.rows[lon].ends=0;
    // Ray back (row default) and names pinned at the left edge.
    g_first_bar=SV(2026,11,16,0,0);                                                                                 // the chart's oldest candle: Monday 00:00
    g_pact.rows[lon].ray=true;g_pact.pin_left=true;g_dirty=true;Render();
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0==-1440);int p=-1;for(int q=0;q<g_pplabel_n;q++)if(g_pplabel[q].w>0 && g_pplabel[q].x==4 && g_pplabel[q].text=="LNH")p=q;CHECK(p>=0);}
    g_pact.rows[lon].ray=false;g_pact.pin_left=false;
    // Below the visible prices: an arrow at the edge, unless switched off.
    g_height=280;g_dirty=true;Render();
    {bool below=false,taken=false;for(int k=0;k<g_ppoff_n;k++){if(g_ppoff[k].occ==l && g_ppoff[k].part==1 && g_ppoff[k].y==315)below=true;if(g_ppoff[k].occ==l && g_ppoff[k].part==0)taken=true;}
     CHECK(below && !taken);}                                                                                       // a taken level gets no arrow
    g_pact.offscreen=false;g_dirty=true;Render();CHECK(g_ppoff_n==0);
    g_pact.offscreen=true;g_height=600;g_dirty=true;Render();
    // ---- hover: what it is, its price, when it formed and whether it was taken
    {int occ=-1,part=-1;CHECK(FindPPAt(500,286,occ,part) && occ==l && part==0);
     MQLArr<string> lines;color accent=clrNONE;PPTip(occ,part,lines,accent);
     std::vector<string> v(lines.v.begin(),lines.v.end());
     CHECK(lines[0]=="LNH" && PPHasLine(v,"Price\t1.10500") && PPHasLine(v,"Status\tTaken Tue 20:05") && PPHasLine(v,"Formed\tTue 12:12") && accent==clrRoyalBlue);}
    g_pact.rows[fvg].parts=FPPP_BOX;g_dirty=true;Render();
    {int occ=-1,part=-1;CHECK(FindPPAt(660,297,occ,part) && occ==fv && part==3);
     MQLArr<string> lines;color accent=clrNONE;PPTip(occ,part,lines,accent);std::vector<string> v(lines.v.begin(),lines.v.end());
     CHECK(lines[0]=="NY FPFVG AM "+Glyph(0x25BC) && PPHasLine(v,"Top\t1.10180") && PPHasLine(v,"Bottom\t1.10010") && PPHasLine(v,"Status\tFilled Tue 19:30"));}
    g_pact.rows[fvg].parts=FPPP_BOX|FPPP_CE;g_dirty=true;Render();

    // ---- select one: ray it back or hide it on this chart, or open its row
    g_pflag_store="mem.pts";g_disk.erase("mem.pts");g_pflag_n=0;
    CHECK(PPPress(500,285) && g_psel_uid==g_pact.rows[lon].uid && g_psel_key==dtue && g_psel_part==0);
    g_dirty=true;Render();CHECK(g_psel==l);
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.RayB"))>=0 && RegFind(UIS("X.RayF"))>=0 && RegFind(UIS("X.Hide"))>=0 && RegFind(UIS("X.Row"))>=0 && HitUI(g_pchip_x+5,g_pchip_y+5));
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].sel && g_ppline[k].width==2 && g_ppline[k].alpha==255);}      // selected: thicker, full strength
    {int k=LineOf(l,1);CHECK(k>=0 && !g_ppline[k].sel && g_ppline[k].width==1);}                                  // only the line clicked
    PPChipClick("RayB");g_dirty=true;Render();
    CHECK(g_pflag_n==1 && g_pflags[0].part==0 && g_pflags[0].flags==1 && g_disk.count("mem.pts")==1 && g_ppline[LineOf(l,0)].x0==-1440 && g_ppline[LineOf(l,1)].x0==587);
    CHECK(LineOf(OccOf(lon,dmon),0)>=0 && g_ppline[LineOf(OccOf(lon,dmon),0)].x0<0);                               // only that day's London high
    PPChipClick("RayB");g_dirty=true;Render();CHECK(g_pflag_n==0 && g_ppline[LineOf(l,0)].x0==312);
    g_pact.rows[lon].ray=true;PPChipClick("RayB");CHECK(g_pflag_n==1 && g_pflags[0].flags==2);g_dirty=true;Render();  // the row rays; this line not
    CHECK(g_ppline[LineOf(l,0)].x0==312 && g_ppline[LineOf(l,1)].x0==-1440 && FPPRay(g_pocc[OccOf(lon,dmon)],g_pact.rows[lon]));
    PPChipClick("RayB");CHECK(g_pflag_n==0);g_pact.rows[lon].ray=false;
    PPChipClick("Hide");g_dirty=true;Render();
    CHECK(g_psel_uid==0 && LineOf(l,0)<0 && LineOf(l,1)>=0 && PPHiddenCount(g_pact.rows[lon].uid)==1);           // London's high hidden, its low still there
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.RayB"))<0);
    PPLoadFlags();CHECK(g_pflag_n==1 && g_pflags[0].key==dtue && g_pflags[0].part==0 && g_pflags[0].flags==4);   // read back from the file
    PPShowHidden(g_pact.rows[lon].uid);g_dirty=true;Render();CHECK(g_pflag_n==0 && LineOf(l,0)>=0);
    CHECK(PPPress(500,285));{long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);CHECK(g_psel_uid==0);}   // Esc
    BeginMouse(500,285);CHECK(g_psel_uid==g_pact.rows[lon].uid);BeginMouse(500,100);CHECK(g_psel_uid==0);                         // a click elsewhere
    CHECK(PPPress(500,285));PPChipClick("Row");CHECK(g_peditor && g_ptab==3 && g_ppage==3);ClosePoints();PPClearSel();

    // ---- alerts: once, when price takes a level of a row that asks for it
    {
     int s0=g_sounds,p0=g_pushes;
     g_pact.rows[lon].alert=true;g_pact.alert_sound=true;g_pact.alert_push=true;
     g_test_now=SV(2026,11,17,13,5)+30;PPMakeBars(g_test_now);PPBuild();
     int i=OccOf(lon,dtue);g_pocc[i].state=0;PPRead(i,g_test_now);PPResetTaken(g_pocc[i],FPPK_WINDOW);
     for(int k=0;k<5;k++)PPScanAlert(i,g_test_now);
     CHECK(g_pocc[i].tk[0]==SV(2026,11,17,13,5) && g_sounds==s0+1 && g_pushes==p0+1);
     PPResetTaken(g_pocc[i],FPPK_WINDOW);for(int k=0;k<5;k++)PPScanAlert(i,g_test_now);CHECK(g_sounds==s0+1);    // another chart: already claimed
     int as=OccOf(asia,dtue);g_pact.rows[asia].alert=true;g_pocc[as].state=0;PPRead(as,g_test_now);PPResetTaken(g_pocc[as],FPPK_WINDOW);
     for(int k=0;k<5;k++)PPScanAlert(as,g_test_now);
     CHECK(g_pocc[as].tk[0]==SV(2026,11,17,5,12) && g_sounds==s0+1);                                               // taken hours ago: no alert
     g_test_now=SV(2026,11,17,13,59)+20;PPMakeBars(g_test_now);for(int k=0;k<5;k++)PPScanAlert(i,g_test_now);
     CHECK(g_pocc[i].scan_to==SV(2026,11,17,13,59) && g_sounds==s0+1);                                              // up to date (the forming candle is read again)
     g_test_now=SV(2026,11,17,14,0)+20;PPMakeBars(g_test_now);PPSetBar(2026,11,17,14,0,1.1,1.1001,1.0960,1.0965);
     PPTail(g_test_now);CHECK(g_pocc[i].tk[1]==0 && g_sounds==s0+1);                                               // the forming candle, not low enough yet
     CHECK(g_pocc[i].tk[6]==SV(2026,11,17,14,0));                                                                   // (it reached London's 25%, not shown: no alert)
     g_test_now+=20;PPSetBar(2026,11,17,14,0,1.1,1.1001,1.0940,1.0945);
     CHECK(PPTail(g_test_now) && g_pocc[i].tk[1]==SV(2026,11,17,14,0) && g_sounds==s0+2 && g_pushes==p0+2);        // it grows and takes London's low
     CHECK(!PPTail(g_test_now) && g_sounds==s0+2);
     g_pact.rows[lon].alert=false;g_pact.rows[asia].alert=false;
    }

    // ---- the Price points window
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);
    g_pstore="mem.points";g_disk.erase("mem.points");g_pcfg=pc;g_pact=g_pcfg;g_pocc_dirty=true;
    CHECK(SavePoints() && g_disk.count("mem.points")==1);
    OpenPoints();CHECK(g_peditor && g_pedit.count==30 && g_ptab==3);
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.Tab3"))>=0 && RegFind(UIS("N.Name1"))>=0 && RegFind(UIS("T.Points"))>=0);
    CHECK(HitUI(g_panel_x+U(FPP_PANEL_WIDTH)-5,g_panel_y+10));
    OpenZones();CHECK(!g_zeditor);OpenRisk();CHECK(!g_reditor);ToggleList();CHECK(!g_list);                        // one window at a time
    {g_count=1;MakeFib(g_sets[0],95,"Fib",false,PERIOD_H1);g_selected=0;OpenEditor();CHECK(!g_editor);g_count=0;g_selected=-1;}
    // The table: rows and parts switched, previewed on the chart.
    PointsClick("On1");CHECK(g_pedit.rows[0].enabled && g_pact.rows[0].enabled && g_pocc_dirty);
    PointsClick("P"+IntegerToString(FPPP_BOX)+"_1");CHECK((g_pedit.rows[0].parts&FPPP_BOX)==0);
    PointsClick("P"+IntegerToString(FPPP_H|FPPP_L)+"_19");CHECK((g_pedit.rows[18].parts&(FPPP_H|FPPP_L))==(FPPP_H|FPPP_L));
    PointsClick("P"+IntegerToString(FPPP_O)+"_25");CHECK((g_pedit.rows[24].parts&FPPP_O)==0);                    // not a part of a window
    // Times: HH:MM, checked.
    g_ppage=0;g_ui_dirty=true;BuildUI();g_edit_error=false;
    ObjectSetString(0,UIS("N.Start6"),OBJPROP_TEXT,"25:00");PEndEdit(UIS("N.Start6"));CHECK(g_pedit.rows[5].start==480 && g_edit_error);
    g_ui_dirty=true;BuildUI();
    ObjectSetString(0,UIS("N.Start6"),OBJPROP_TEXT,"7:45");PEndEdit(UIS("N.Start6"));CHECK(g_pedit.rows[5].start==465);
    // The same start and end (1.71.01): the row draws that minute's opening price (an Open row).
    {FPPoint keep=g_pedit.rows[5];g_edit_error=false;
     ObjectSetString(0,UIS("N.End6"),OBJPROP_TEXT,"07:45");PEndEdit(UIS("N.End6"));
     CHECK(g_pedit.rows[5].kind==FPPK_OPEN && g_pedit.rows[5].start==465 && g_pedit.rows[5].parts==FPPP_O && !g_edit_error);
     CHECK(g_status=="Start and end the same: this row now draws the opening price at 07:45 New York. H, L, C and the rest: that candle (its ... options set how long).");
     CHECK(g_pedit.rows[5].len==60);                                                                               // an hour-long candle to start with
     // Shown with the same start and end. A new start (not yet confirmed) moves both; a different end
     // makes it a range again, with the parts it had.
     g_ui_dirty=true;BuildUI();CHECK(RegType(UIS("N.End6"))==OBJ_EDIT && ObjectGetString(0,UIS("N.End6"),OBJPROP_TEXT)=="07:45");
     ObjectSetString(0,UIS("N.Start6"),OBJPROP_TEXT,"10:00");CHECK(HarvestPointEdits());
     CHECK(g_pedit.rows[5].kind==FPPK_OPEN && g_pedit.rows[5].start==600 && ObjectGetString(0,UIS("N.End6"),OBJPROP_TEXT)=="10:00");
     CHECK(HarvestPointEdits() && g_pedit.rows[5].kind==FPPK_OPEN && g_pedit.rows[5].start==600);
     ObjectSetString(0,UIS("N.End6"),OBJPROP_TEXT,"11:00");PEndEdit(UIS("N.End6"));
     CHECK(g_pedit.rows[5].kind==FPPK_WINDOW && g_pedit.rows[5].start==600 && g_pedit.rows[5].end==660 && g_pedit.rows[5].parts==keep.parts);
     CHECK(g_status=="A different end: this row now draws the high and low from 10:00 to 11:00 New York.");
     // Both boxes typed before a click, read in either order: the range typed.
     auto Both=[&](const char *st,const char *en,bool start_first){
        g_pedit.rows[5]=keep;g_pedit.rows[5].kind=FPPK_OPEN;g_pedit.rows[5].start=465;g_pedit.rows[5].end=465;g_pedit.rows[5].parts=FPPP_O;
        g_ui_dirty=true;BuildUI();
        ObjectSetString(0,UIS("N.Start6"),OBJPROP_TEXT,st);ObjectSetString(0,UIS("N.End6"),OBJPROP_TEXT,en);
        if(start_first){PEndEdit(UIS("N.Start6"));PEndEdit(UIS("N.End6"));}else{PEndEdit(UIS("N.End6"));PEndEdit(UIS("N.Start6"));}};
     Both("09:00","09:30",true);CHECK(g_pedit.rows[5].kind==FPPK_WINDOW && g_pedit.rows[5].start==540 && g_pedit.rows[5].end==570);
     Both("09:00","09:30",false);CHECK(g_pedit.rows[5].kind==FPPK_WINDOW && g_pedit.rows[5].start==540 && g_pedit.rows[5].end==570);
     Both("09:00","07:45",true);CHECK(g_pedit.rows[5].kind==FPPK_OPEN && g_pedit.rows[5].start==540);       // only the start changed
     Both("09:00","07:45",false);CHECK(g_pedit.rows[5].kind==FPPK_OPEN && g_pedit.rows[5].start==540);
     // Typed one after the other, 08:00-10:00 to 10:00-11:00: the start meets the old end on the way.
     g_pedit.rows[5]=keep;g_pedit.rows[5].start=480;g_pedit.rows[5].end=600;g_pedit.rows[5].parts|=FPPP_CE|FPPP_Q;int pk=g_pedit.rows[5].parts;
     g_ui_dirty=true;BuildUI();ObjectSetString(0,UIS("N.Start6"),OBJPROP_TEXT,"10:00");PEndEdit(UIS("N.Start6"));CHECK(g_pedit.rows[5].kind==FPPK_OPEN);
     g_ui_dirty=true;BuildUI();ObjectSetString(0,UIS("N.End6"),OBJPROP_TEXT,"11:00");PEndEdit(UIS("N.End6"));
     CHECK(g_pedit.rows[5].kind==FPPK_WINDOW && g_pedit.rows[5].start==600 && g_pedit.rows[5].end==660 && g_pedit.rows[5].parts==pk);
     // Another row's parts aren't taken: a range made from an Open row of its own draws high and low.
     {int mo=-1;for(int r=0;r<g_pedit.count;r++)if(g_pedit.rows[r].kind==FPPK_OPEN && g_pedit.rows[r].start==0){mo=r;break;}
      CHECK(mo>=0);FPPoint km=g_pedit.rows[mo];
      g_pedit.rows[5]=keep;g_pedit.rows[5].parts=FPPP_H|FPPP_L|FPPP_CE|FPPP_Q;                                    // parts of its own
      g_ui_dirty=true;BuildUI();ObjectSetString(0,UIS("N.End6"),OBJPROP_TEXT,"07:45");PEndEdit(UIS("N.End6"));   // keeps row 6's parts
      g_pedit.rows[mo].end=60;PPMakeRange(mo,60);CHECK(g_pedit.rows[mo].kind==FPPK_WINDOW && g_pedit.rows[mo].parts==(FPPP_H|FPPP_L));
      g_pedit.rows[mo]=km;}
     g_pedit.rows[5]=keep;}
    g_ppage=2;g_ui_dirty=true;BuildUI();
    ObjectSetString(0,UIS("N.End19"),OBJPROP_TEXT,"10:15");PEndEdit(UIS("N.End19"));CHECK(g_pedit.rows[18].len==45);
    ObjectSetString(0,UIS("N.End19"),OBJPROP_TEXT,"14:00");PEndEdit(UIS("N.End19"));CHECK(g_pedit.rows[18].len==45);  // over 4 hours: refused
    g_ui_dirty=true;BuildUI();
    PointsClick("Tab0");g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.Days"))>=0 && RegFind(UIS("N.Week0"))>=0);
    ObjectSetString(0,UIS("N.Days"),OBJPROP_TEXT,"90");PEndEdit(UIS("N.Days"));CHECK(g_pedit.days_back==90);
    g_edit_error=false;ObjectSetString(0,UIS("N.Weeks"),OBJPROP_TEXT,"x");PEndEdit(UIS("N.Weeks"));CHECK(g_pedit.weeks_back==4 && g_edit_error);
    g_ui_dirty=true;BuildUI();
    PointsClick("EndTaken");CHECK(!g_pedit.end_taken && !g_pact.end_taken);PointsClick("EndTaken");
    PointsClick("Taken2");CHECK(g_pedit.taken_show==2);PointsClick("Taken0");
    PointsClick("Week1");CHECK(g_pedit.week_open==1 && g_pocc_dirty);PointsClick("Week0");
    PointsClick("Grp3");CHECK(!g_pedit.group_on[3]);PointsClick("Grp3");
    {int s0=g_sounds;PointsClick("Test");CHECK(g_sounds==s0+1);}
    PointsClick("Tab1");PointsClick("Lbl2");CHECK(g_pedit.label_mode==2);PointsClick("FsUp");CHECK(g_pedit.label_size==11);
    PointsClick("Merge");CHECK(!g_pedit.merge);PointsClick("TfDn5");CHECK(g_pedit.group_tf[5]==18);
    PointsClick("Tab2");g_ui_dirty=true;BuildUI();CHECK(g_slider_on && RegFind(UIS("N.OpThumb"))>=0);
    PointsClick("Tint1");CHECK(g_pedit.tint==1);PointsClick("Range");CHECK(g_pedit.range_fill);
    SliderMouse(g_slider_x0+(g_slider_x1-g_slider_x0)/2,g_slider_y0+5,true,false);SliderMouse(g_slider_x0+(g_slider_x1-g_slider_x0)/2,g_slider_y0+5,false,true);
    CHECK(g_pedit.opacity==50 && g_pact.opacity==50);
    // Dropdowns and colour of a row (London is on page 4).
    PointsClick("Tab3");g_ppage=3;g_ui_dirty=true;BuildUI();
    PointsClick("Style26");CHECK(g_popup==20 && g_popup_items==6);DropdownChoice(2);ClosePopup();CHECK(g_pedit.rows[25].style==1);
    PointsClick("Ends26");CHECK(g_popup==23 && g_popup_items==7);DropdownChoice(6);ClosePopup();CHECK(g_pedit.rows[25].ends==2);
    PointsClick("Label26");CHECK(g_popup==22);DropdownChoice(3);ClosePopup();CHECK(g_pedit.rows[25].label==3);
    PointsClick("Width26");CHECK(g_popup==21);DropdownChoice(2);ClosePopup();CHECK(g_pedit.rows[25].width==3);
    PointsClick("Color26");CHECK(g_popup==3 && g_picker_target==-2025);PickApply(clrGold);
    CHECK(g_pedit.rows[25].ink==clrGold && g_pact.rows[25].ink==clrGold && g_popup==0);
    // A row's options: they stay open while the table behind them is rebuilt.
    g_ui_dirty=true;BuildUI();
    PointsClick("More26");CHECK(g_popup==16 && g_popup_row==25 && RegFind(Obj("Q.Ray"))>=0 && RegFind(Obj("Q.HName"))>=0 && RegFind(Obj("Q.S1"))>=0);
    PPPopupClick(Obj("Q.Ray"));CHECK(g_pedit.rows[25].ray && g_ppopup_reopen==25 && g_ui_dirty);
    ClosePopup();BuildUI();CHECK(g_popup==16 && g_popup_row==25 && g_ppopup_reopen==-1);
    PPPopupClick(Obj("Q.Alert"));ClosePopup();BuildUI();CHECK(g_pedit.rows[25].alert && g_popup==16);
    PPPopupClick(Obj("Q.S1"));ClosePopup();BuildUI();CHECK(g_pedit.rows[25].sample==1);
    PPPopupClick(Obj("Q.S0"));ClosePopup();BuildUI();
    ObjectSetString(0,Obj("Q.HName"),OBJPROP_TEXT," London high ");PPPopupEndEdit(Obj("Q.HName"));CHECK(g_pedit.rows[25].hname=="London high");
    ObjectSetString(0,Obj("Q.SName"),OBJPROP_TEXT," LDN ");PPPopupEndEdit(Obj("Q.SName"));CHECK(g_pedit.rows[25].sname=="LDN");   // name on the chart (1.69)
    ObjectSetString(0,Obj("Q.SName"),OBJPROP_TEXT,"");PPPopupEndEdit(Obj("Q.SName"));CHECK(g_pedit.rows[25].sname=="");
    PPPopupClick(Obj("Q.G1"));ClosePopup();BuildUI();CHECK(g_pedit.rows[25].group==1 && g_popup==16);
    PPPopupClick(Obj("Q.K3"));ClosePopup();BuildUI();CHECK(g_pedit.rows[25].kind==FPPK_FVG && g_pedit.rows[25].parts==(FPPP_BOX|FPPP_CE) && RegFind(Obj("Q.Len"))>=0);
    ObjectSetString(0,Obj("Q.Len"),OBJPROP_TEXT,"45");PPPopupEndEdit(Obj("Q.Len"));CHECK(g_pedit.rows[25].len==45);
    ObjectSetString(0,Obj("Q.Len"),OBJPROP_TEXT,"abc");PPPopupEndEdit(Obj("Q.Len"));CHECK(g_pedit.rows[25].len==45);
    PPPopupClick(Obj("Q.Done"));CHECK(g_popup==0);
    {uint u=g_pedit.rows[24].uid;PPSetFlags(u,dtue,-1,4,0);g_ui_dirty=true;BuildUI();
     PointsClick("More25");CHECK(RegFind(Obj("Q.Show"))>=0);PPPopupClick(Obj("Q.Show"));CHECK(PPHiddenCount(u)==0);ClosePopup();}
    // Sorting: by name (again to reverse), by time of day (evening rows first, periods last).
    PointsClick("SortName");CHECK(g_pedit.rows[0].name=="Asia" && g_psort==1 && !g_psort_desc && g_ui_dirty);
    PointsClick("SortName");CHECK(g_pedit.rows[0].name=="Week" && g_psort_desc && FindRow(g_pedit,"Asia")>=0 && g_pedit.rows[FindRow(g_pedit,"Asia")].start==1140);   // stale table: rows found by identity
    PointsClick("SortTime");CHECK(g_pedit.rows[0].name=="NWOG" && g_pedit.rows[1].name=="NDOG" && g_pedit.rows[2].name=="Asia" && g_pedit.rows[29].name=="Month");
    // Add (in the filtered group), remove, defaults.
    PointsClick("Flt4");CHECK(g_pfilter==3);
    PPSetFlags(31,dtue,-1,4,0);CHECK(FPPNewUid(g_pedit)==32);PPSetFlags(31,dtue,-1,0,0);                                     // never an identity with stored levels
    PointsClick("Add");CHECK(g_pedit.count==31 && g_pedit.rows[30].kind==FPPK_FVG && g_pedit.rows[30].group==3 && g_pedit.rows[30].uid==31);
    PointsClick("Flt1");PointsClick("Add");CHECK(g_pedit.count==32 && g_pedit.rows[31].kind==FPPK_WINDOW && g_pedit.rows[31].group==4 && g_pfilter==-1);
    PointsClick("Remove32");
    {FPPointConfig before=g_pedit;PointsClick("Remove31");          // the table still shows row 32: its boxes are skipped
     bool same=g_pedit.count==before.count-1 && g_pedit.days_back==before.days_back && g_pedit.weeks_back==before.weeks_back && g_pedit.months_back==before.months_back
               && g_pedit.label_size==before.label_size && g_pedit.opacity==before.opacity && g_pedit.taken_show==before.taken_show && g_pedit.week_open==before.week_open
               && g_pedit.label_mode==before.label_mode && g_pedit.tint==before.tint && g_pedit.enabled==before.enabled && g_pedit.end_taken==before.end_taken;
     for(int g=0;g<FPP_GROUPS;g++)same=same && g_pedit.group_tf[g]==before.group_tf[g] && g_pedit.group_on[g]==before.group_on[g];
     for(int i=0;i<30;i++)same=same && g_pedit.rows[i].uid==before.rows[i].uid && g_pedit.rows[i].start==before.rows[i].start && g_pedit.rows[i].end==before.rows[i].end;
     CHECK(same);}
    CHECK(g_pedit.count==30);
    PointsClick("Defaults");CHECK(g_pedit.count==30 && g_pedit.rows[25].name=="London" && g_pedit.rows[25].kind==FPPK_WINDOW && !g_pedit.rows[0].enabled);
    // Cancel: nothing kept. OK: saved for every chart of the workspace.
    PointsClick("On1");PointsClick("Cancel");CHECK(!g_peditor && !g_pact.rows[0].enabled && !g_pcfg.rows[0].enabled);
    OpenPoints();PointsClick("On1");PointsClick("OK");CHECK(!g_peditor && g_pcfg.rows[0].enabled);
    {FPPointConfig back;CHECK(FPPReadFile("mem.points",back) && back.rows[0].enabled);}
    // Presets: saved, loaded; two built in (read-only).
    OpenPoints();g_preset_name="My points";PresetBrowser(true);CHECK(g_popup==4 && g_preset_points && !g_preset_zones);
    PresetAction();CHECK(g_disk.count("FibonacciPro\\Presets\\My points.fpt")==1);
    PresetBrowser(false);CHECK(g_preset_count==3 && g_preset_names[0]==FPP_BUILTIN_ICT && g_preset_names[1]==FPP_BUILTIN_OFF && g_preset_names[2]=="My points");
    ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,FPP_BUILTIN_OFF);PresetAction();
    {bool any=false;for(int i=0;i<g_pedit.count;i++)if(g_pedit.rows[i].enabled)any=true;CHECK(!any && g_pedit.count==30);}
    PresetBrowser(false);ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,"My points");PresetAction();CHECK(g_pedit.rows[0].enabled && g_pedit.rows[1].enabled);
    PresetBrowser(false);ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,FPP_BUILTIN_ICT);PresetDelete();
    CHECK(g_texts[Obj("R.Message")].find("can't be deleted")!=string::npos);
    PresetBrowser(true);ObjectSetString(0,Obj("R.Name"),OBJPROP_TEXT,FPP_BUILTIN_ICT);PresetAction();
    CHECK(g_texts[Obj("R.Message")].find("read-only")!=string::npos);
    ClosePopup();PointsClick("Cancel");
    // ---- the toolbar button and the shortcut
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("T.Points"))>=0 && HitPointsButton(g_toolbar_x+U(FP_TOOLBAR_WIDTH-200),g_toolbar_y+U(5)));
    CHECK(!HitPointsButton(g_toolbar_x+U(FP_TOOLBAR_WIDTH-150),g_toolbar_y+U(5)));                                    // that is Risk
    TogglePointsShown();CHECK(!g_pcfg.enabled && !g_pact.enabled);TogglePointsShown();CHECK(g_pcfg.enabled && g_pact.enabled);
    {int key=0;bool c=false,s=false,al=false;CHECK(ParseHotkey(InpPointsHotkey,key,c,s,al) && key=='L' && c && s && !al);}
    g_points_key='K';CHECK(ShortcutsClash());g_points_key='L';CHECK(!ShortcutsClash());
    Click(UIS("T.Points"));CHECK(g_peditor);Click(UIS("T.Points"));CHECK(!g_peditor);

    // ---- once a second: a live window becomes final and is scanned; at 17:00 the trading day rolls
    {
     g_pcfg=pc;g_pact=g_pcfg;g_pocc_dirty=true;g_test_now=SV(2026,11,17,16,59);PPMakeBars(g_test_now);
     ulong tk=900000;
     for(int k=0;k<30;k++){tk+=1000;PPTick(tk);}
     int nyo=OccOf(nys,dtue);CHECK(nyo>=0 && g_pocc[nyo].live && g_pocc[nyo].state==1 && g_pocc[nyo].hi==1.1051 && g_pp_daykey==(int)dtue);
     PPTick(tk+10);CHECK(g_pp_tick==tk);                                                       // not again within the second
     g_test_now=SV(2026,11,17,17,1);PPMakeBars(g_test_now);
     for(int k=0;k<30;k++){tk+=1000;PPTick(tk);}
     nyo=OccOf(nys,dtue);
     CHECK(g_pp_daykey==(int)(dtue+1) && nyo>=0 && !g_pocc[nyo].live && g_pocc[nyo].state==1 && g_pocc[nyo].formed==SV(2026,11,17,17,0) && g_pocc[nyo].scan_to==0);   // no candles until the 18:00 reopen
     CHECK(OccOf(nys,dtue+1)>=0 && g_pocc[OccOf(nys,dtue+1)].future);                         // Wednesday's session: not yet
     g_points_key_held=true;{long lp=76;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYUP,lp,dp,sp);CHECK(!g_points_key_held);}
    }
    // ---- numbered drawing names per timeframe and type
    g_count=0;g_next_uid=100;
    FPSetup s1;MakeFib(s1,1,"",false,PERIOD_H1);s1.kind=FPK_FVG;s1.dir=1;s1.name=FPDefaultName(s1);g_sets[g_count++]=s1;
    CHECK(s1.name=="H1 FVG 1 "+Glyph(0x25B2));
    FPSetup s2=s1;s2.uid=2;s2.dir=2;s2.name=FPDefaultName(s2);CHECK(s2.name=="H1 FVG 2 "+Glyph(0x25BC));g_sets[g_count++]=s2;   // both directions share the count
    FPSetup s3=s1;s3.uid=3;s3.source_tf=PERIOD_M15;s3.name=FPDefaultName(s3);CHECK(s3.name=="M15 FVG 1 "+Glyph(0x25B2));g_sets[g_count++]=s3;   // each timeframe its own
    FPSetup s4=s1;s4.uid=4;s4.name="H1 FVG "+Glyph(0x25B2);g_sets[g_count++]=s4;   // a 1.65 name: no number (counts as 1)
    FPSetup s5=s1;s5.uid=5;s5.name="H1 FVG 7";g_sets[g_count++]=s5;                // numbers in use are kept
    FPSetup s6=s1;s6.uid=6;s6.name="H1 FVG london";g_sets[g_count++]=s6;           // a name of your own
    FPSetup s7=s1;s7.uid=7;CHECK(FPDefaultName(s7)=="H1 FVG 8 "+Glyph(0x25B2));
    CHECK(FPNextNumber(g_sets[4])==3);                                                       // a drawing is not counted against itself
    CHECK(FPNameNumber("H1 FVG 12 "+Glyph(0x25B2),"H1 FVG")==12 && FPNameNumber("H1 FVG","H1 FVG")==1 && FPNameNumber("H1 FVGX","H1 FVG")==0);
    CHECK(FPNameNumber("H1 FVG copy 5","H1 FVG")==0 && FPNameNumber("H1 FVG 1234567","H1 FVG")==0 && FPNameNumber("H1 FVG ","H1 FVG")==0);
    {FPSetup ln;MakeFib(ln,8,"",true,PERIOD_H1);ln.kind=FPK_NONE;CHECK(FPDefaultName(ln)=="H1 Line 1");
     ln.kind=FPK_KH;ln.name="H1 KH 1";g_sets[g_count++]=ln;FPSetup ln2=ln;ln2.uid=9;CHECK(FPDefaultName(ln2)=="H1 KH 2");}
    // Duplicates: a typed name gets the next number; a name of your own gets "copy".
    g_selected=0;g_store="mem.bin";g_editor=false;g_armed=false;g_drag=0;
    DuplicateSelected();CHECK(g_count==8 && g_sets[7].name=="H1 FVG 8 "+Glyph(0x25B2));
    g_selected=5;DuplicateSelected();CHECK(g_count==9 && g_sets[8].name.find("H1 FVG london copy")==0);
    g_count=0;g_selected=-1;g_zact.enabled=true;g_zcfg.enabled=true;
   }

   // ==== 1.68: ray back to the chart's first candle, taken lines to the end of their day or
   // week, quadrants and octants, bold labels, 120 days back (M5 where the M1 history ends)
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_first_bar=0;
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem68.pts";g_disk.erase("mem68.pts");
    g_pocc_n=0;                                                                                                    // nothing kept from the 1.67 tests' candles
    long dfri=FPDaysFromCivil(2026,11,13),dmon=dfri+3,dtue=dfri+4;
    FPPointConfig pc;FPPDefaults(pc);
    int lon=FindRow(pc,"London"),asia=FindRow(pc,"Asia"),nys=FindRow(pc,"New York"),fvg=FindRow(pc,"NY FPFVG AM"),org=FindRow(pc,"ORG"),day=FindRow(pc,"Day");
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);

    // ---- quadrants and octants: one switch each, for every kind with a range
    CHECK((FPPAllowed(FPPK_WINDOW)&(FPPP_Q|FPPP_E))==(FPPP_Q|FPPP_E) && (FPPAllowed(FPPK_GAP)&FPPP_Q)!=0 && (FPPAllowed(FPPK_FVG)&FPPP_E)!=0
          && (FPPAllowed(FPPK_OB)&FPPP_Q)!=0 && (FPPAllowed(FPPK_PERIOD)&(FPPP_Q|FPPP_E))==(FPPP_Q|FPPP_E) && FPPAllowed(FPPK_OPEN)==FPPAllowed(FPPK_PERIOD));
    CHECK(FPPBitOf(6)==FPPP_Q && FPPBitOf(7)==FPPP_Q && FPPBitOf(8)==FPPP_E && FPPBitOf(11)==FPPP_E && FPPBitOf(2)==FPPP_CE && FPPBitOf(5)==FPPP_C);
    CHECK(FPPPartName(pc.rows[lon],6)=="LN 25%" && FPPPartName(pc.rows[lon],7)=="LN 75%" && FPPPartName(pc.rows[lon],8)=="LN 12.5%" && FPPPartName(pc.rows[lon],11)=="LN 87.5%");
    CHECK((FPPTakeable(FPPK_WINDOW)&(1<<3))==0 && (FPPTakeable(FPPK_WINDOW)&(1<<11))!=0 && FPPTakeable(FPPK_OPEN)==FPPTakeable(FPPK_PERIOD));
    g_pcfg=pc;g_pcfg.days_back=3;g_pcfg.rows[lon].parts|=FPPP_Q|FPPP_E;g_pcfg.rows[nys].parts|=FPPP_Q;g_pcfg.rows[fvg].enabled=true;g_pcfg.rows[fvg].parts|=FPPP_E;
    g_pact=g_pcfg;g_pocc_dirty=true;
    for(int f=0;f<40;f++){g_dirty=true;Render();}
    int l=OccOf(lon,dtue),ny=OccOf(nys,dtue),fv=OccOf(fvg,dtue);
    CHECK(l>=0 && ny>=0 && fv>=0);
    CHECK(std::fabs(FPPLevel(g_pocc[l],6)-1.0975)<1e-12 && std::fabs(FPPLevel(g_pocc[l],7)-1.1025)<1e-12 && std::fabs(FPPLevel(g_pocc[l],8)-1.09625)<1e-12
          && std::fabs(FPPLevel(g_pocc[l],9)-1.09875)<1e-12 && std::fabs(FPPLevel(g_pocc[l],10)-1.10125)<1e-12 && std::fabs(FPPLevel(g_pocc[l],11)-1.10375)<1e-12);
    // From the window's end; taken where price reaches them; quadrants lighter, octants lighter still; dotted.
    {int k=LineOf(l,6);CHECK(k>=0 && g_ppline[k].x0==720 && g_ppline[k].x1==999 && g_ppline[k].y==308 && g_ppline[k].style==STYLE_DOT && g_ppline[k].alpha==200 && g_pocc[l].tk[6]==0);}
    {int k=LineOf(l,7);CHECK(k>=0 && g_pocc[l].tk[7]==SV(2026,11,17,12,30) && g_ppline[k].x1==750 && g_ppline[k].alpha==200*90/255);}
    {int k=LineOf(l,8);CHECK(k>=0 && g_pocc[l].tk[8]==0 && g_ppline[k].x1==999 && g_ppline[k].alpha==150);}
    CHECK(g_pocc[l].tk[10]==SV(2026,11,17,12,30) && g_pocc[l].tk[11]==SV(2026,11,17,12,30) && g_pocc[l].tk[9]==0);
    g_width=2000;g_dirty=true;Render();                                                                           // wide enough to show 17:00, still to come
    CHECK(LineOf(ny,6)<0 && LineOf(ny,0)>=0);                                                                     // a live window: its quadrants not until it ends
    g_width=1000;g_dirty=true;Render();
    CHECK(LineOf(fv,8)>=0 && std::fabs(FPPLevel(g_pocc[fv],8)-(1.1001+0.0017*0.125))<1e-12);                        // an FVG's octants
    CHECK(LabelWith("25%")>=0 && LabelWith("87.5%")>=0 && LabelWith("LN 25%")<0);                              // short labels: the hover names them
    {int occ=-1,part=-1;CHECK(FindPPAt(800,308,occ,part) && occ==l && part==6);
     MQLArr<string> lines;color accent=clrNONE;PPTip(occ,part,lines,accent);std::vector<string> v(lines.v.begin(),lines.v.end());
     CHECK(lines[0]=="LN 25%" && PPHasLine(v,"Price\t1.09750") && PPHasLine(v,"Status\tNot taken yet"));}
    g_pact.label_mode=2;g_dirty=true;Render();CHECK(LabelWith("25% 1.09750")>=0);g_pact.label_mode=0;

    // ---- taken lines run to the take, or to the end of that trading day or week
    CHECK(FPPTakenEnd(SV(2026,11,16,10,23),0)==SV(2026,11,16,10,23));
    CHECK(FPPTakenEnd(SV(2026,11,16,10,23),1)==SV(2026,11,16,17,0) && FPPTakenEnd(SV(2026,11,16,18,30),1)==SV(2026,11,17,17,0));   // the evening: the next trading day
    CHECK(FPPTakenEnd(SV(2026,11,16,10,23),2)==SV(2026,11,20,17,0) && FPPTakenEnd(SV(2026,11,15,18,5),2)==SV(2026,11,20,17,0));    // Sunday's open: that week
    g_xy_t0=SV(2026,11,16,0,0);g_width=2000;g_dirty=true;Render();
    int am=OccOf(asia,dmon);
    CHECK(am>=0 && g_pocc[am].tk[0]==SV(2026,11,16,10,23));                                                      // Monday's Asia high: taken Monday 10:23
    {int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==623);}
    g_pact.taken_end=1;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1020 && g_ppline[k].alpha==90);}   // to Monday 17:00, still faint
    g_pact.taken_end=2;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1999);}                         // Friday 17:00 is still to come
    g_pact.taken_end=0;g_pact.rows[asia].ends=3;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1020);} // per row: the end of that day
    g_pact.end_taken=false;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1020);}                     // ... whatever Parameters say
    g_pact.rows[asia].ends=4;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1999);}
    g_pact.end_taken=true;g_pact.taken_end=1;g_pact.rows[asia].ends=1;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==623);}  // per row: at the take
    g_pact.rows[asia].ends=2;g_dirty=true;Render();{int k=LineOf(am,0);CHECK(k>=0 && g_ppline[k].x1==1999 && g_ppline[k].alpha==255);}          // per row: run on
    g_pact.rows[asia].ends=0;g_pact.taken_end=0;
    // A zone filled earlier today, the day now over: it reaches 17:00.
    g_test_now=SV(2026,11,17,18,30);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);g_width=1000;g_pocc_dirty=true;
    for(int f=0;f<10;f++){g_dirty=true;Render();}
    fv=OccOf(fvg,dtue);
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b>=0 && g_ppbox[b].x1==750);}
    g_pact.taken_end=1;g_dirty=true;Render();{int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b>=0 && g_ppbox[b].x1==1020);}
    g_pact.taken_end=2;g_dirty=true;Render();{int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b>=0 && g_ppbox[b].x1==999);}
    g_pact.taken_end=0;g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_pocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
    l=OccOf(lon,dtue);

    // ---- ray back: to the chart's first candle, and still drawn while the view is before the level
    g_first_bar=SV(2026,11,13,9,0);g_pact.rows[lon].ray=true;g_dirty=true;Render();
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0==(int)((SV(2026,11,13,9,0)-g_xy_t0)/60));}
    g_cull_ok=true;g_xy_t0=SV(2026,11,16,0,0);g_vt0=SV(2026,11,16,0,0);g_vt1=SV(2026,11,16,16,0);g_dirty=true;Render();
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0<0 && g_ppline[k].x1>=g_width-1);}                           // Monday on screen, Tuesday's London high across it
    g_pact.rows[lon].ray=false;g_dirty=true;Render();CHECK(LineOf(l,0)<0);                                        // not rayed: it starts later, off screen
    PPSetFlags(g_pact.rows[lon].uid,dtue,1,1,0);g_dirty=true;Render();                                          // only its low rayed back (1.69)
    CHECK(LineOf(l,0)<0 && LineOf(l,1)>=0 && g_ppline[LineOf(l,1)].x0<0 && g_ppline[LineOf(l,1)].x1>=g_width-1);
    PPSetFlags(g_pact.rows[lon].uid,dtue,1,0,0);
    g_pact.rows[lon].ray=true;g_first_bar=SV(2026,11,16,2,0);g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0==120);}  // history starts on screen
    g_first_bar=0;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x0<=-1000000);}            // history unknown: as far as it goes
    g_cull_ok=false;g_pact.rows[lon].ray=false;g_xy_t0=SV(2026,11,17,0,0);

    // ---- bold labels: for every row, or per row
    {g_dirty=true;Render();int k=LabelWith("LNH");CHECK(k>=0 && !g_pplabel[k].bold);
     int b0=g_bold_sets;g_pact.label_bold=true;g_dirty=true;Render();k=LabelWith("LNH");CHECK(k>=0 && g_pplabel[k].bold && g_bold_sets>b0);
     g_pact.rows[lon].bold=2;g_dirty=true;Render();k=LabelWith("LNH");int a2=LabelWith("ASH");CHECK(k>=0 && !g_pplabel[k].bold && a2>=0 && g_pplabel[a2].bold);  // this row regular
     g_pact.label_bold=false;g_pact.rows[lon].bold=1;g_dirty=true;Render();k=LabelWith("LNH");a2=LabelWith("ASH");CHECK(k>=0 && g_pplabel[k].bold && a2>=0 && !g_pplabel[a2].bold);
     g_pact.rows[lon].bold=0;b0=g_bold_sets;g_dirty=true;Render();CHECK(g_bold_sets==b0);}                         // none bold: the bold font is never set

    // ---- alerts for a quadrant the row shows
    {
     int s0=g_sounds;
     g_pact=pc;g_pact.days_back=3;g_pact.rows[lon].parts|=FPPP_Q;g_pact.rows[lon].alert=true;g_pact.alert_sound=true;
     g_test_now=SV(2026,11,17,12,30)+30;PPMakeBars(g_test_now);PPBuild();
     int i=OccOf(lon,dtue);g_pocc[i].state=0;PPRead(i,g_test_now);
     for(int k=0;k<5;k++)PPScanAlert(i,g_test_now);
     CHECK(g_pocc[i].tk[7]==SV(2026,11,17,12,30) && g_sounds==s0+1);                                               // London 75%, taken at 12:30
     g_pact.rows[lon].parts&=~FPPP_Q;PPResetTaken(g_pocc[i],FPPK_WINDOW);g_pocc[i].scan_to=0;g_gv.clear();
     for(int k=0;k<5;k++)PPScanAlert(i,g_test_now);CHECK(g_sounds==s0+1);                                         // not shown: no alert
     g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);
    }

    // ---- settings: schema 2 keeps the new choices; a 1.67 (schema 1) file still reads
    {FPPointConfig c=pc;c.taken_end=2;c.label_bold=true;c.days_back=120;c.rows[lon].bold=1;c.rows[lon].ends=4;c.rows[asia].ends=3;c.rows[lon].parts|=FPPP_Q|FPPP_E;
     CHECK(FPPWriteFile("t68.points",c));
     FPPointConfig r;CHECK(FPPReadFile("t68.points",r) && r.taken_end==2 && r.label_bold && r.days_back==120 && r.rows[lon].bold==1 && r.rows[lon].ends==4
                           && r.rows[asia].ends==3 && (r.rows[lon].parts&(FPPP_Q|FPPP_E))==(FPPP_Q|FPPP_E));
     c.days_back=121;CHECK(!FPPWriteFile("bad.points",c));c.days_back=120;
     c.taken_end=5;CHECK(!FPPWriteFile("bad.points",c));c.taken_end=0;
     c.rows[2].bold=3;CHECK(!FPPWriteFile("bad.points",c));c.rows[2].bold=0;
     c.rows[2].ends=7;CHECK(!FPPWriteFile("bad.points",c));c.rows[2].ends=0;
     c.rows[FindRow(c,"Midnight open")].parts|=FPPP_BOX;CHECK(!FPPWriteFile("bad.points",c));}                     // a candle row draws no box
    {FPPointConfig old=pc;old.rows[lon].ends=2;old.days_back=45;WritePointsV1("v1.points",old,1024);
     FPPointConfig r;CHECK(FPPReadFile("v1.points",r) && r.count==30 && r.days_back==45 && r.rows[lon].ends==2 && r.rows[1].enabled && r.rows[2].name=="NWOG");
     CHECK(r.taken_end==0 && !r.label_bold && r.rows[lon].bold==0);}                                                 // the new settings at their defaults

    // ---- 120 trading days back; windows, opens and gaps read from M5 where the terminal has no M1
    {g_pact=pc;g_pact.days_back=120;PPBuild();CHECK(OccCount(lon)==120 && OccOf(lon,dtue)>=0);
     long oldest=dtue;for(int i=0;i<g_pocc_n;i++)if(g_pocc[i].row==lon && g_pocc[i].key<oldest)oldest=g_pocc[i].key;
     int wd=0;for(long d=oldest;d<=dtue;d++)if(FPDow(d)>=1 && FPDow(d)<=5)wd++;CHECK(wd==120);}                    // trading days, weekends skipped
    PPSetBar(2026,11,13,9,7,1.1,1.1010,1.0999,1.1);                                                                // Friday's high at 09:07
    {g_m1_from=0;g_pact=pc;g_pact.days_back=3;PPBuild();int lf=OccOf(lon,dfri);PPRead(lf,g_test_now);
     CHECK(g_pocc[lf].hi==1.1010 && g_pocc[lf].th==SV(2026,11,13,9,7));}                                          // with M1: the minute
    g_m1_from=SV(2026,11,16,0,0);                                                                                  // the terminal's M1 history starts on Monday
    {g_pact=pc;g_pact.days_back=3;g_pact.rows[org].enabled=true;g_pact.rows[day].enabled=true;g_pocc_dirty=true;PPBuild();
     int lf=OccOf(lon,dfri),om=OccOf(org,dmon),df=OccOf(day,dfri);
     g_pocc[lf].state=0;PPRead(lf,g_test_now);
     CHECK(g_pocc[lf].state==1 && g_pocc[lf].hi==1.1010 && g_pocc[lf].th==SV(2026,11,13,9,5));                     // from M5: its candle
     g_pocc[om].state=0;PPRead(om,g_test_now);
     CHECK(g_pocc[om].state==1 && g_pocc[om].cl==1.1 && g_pocc[om].tc==SV(2026,11,13,16,10));                     // the ORG close from M5
     g_pocc[df].state=0;PPRead(df,g_test_now);
     CHECK(g_pocc[df].state==1 && g_pocc[df].hi==1.1010 && g_pocc[df].th==SV(2026,11,13,9,5) && g_pocc[df].to==SV(2026,11,13,9,0));   // a period refined with M5
    }
    g_m1_from=0;PPMakeBars(g_test_now);

    // ---- the window: where taken lines end, bold, the Ends choices, quadrant and octant switches, 120 days
    g_pstore="mem68.points";g_disk.erase("mem68.points");g_pcfg=pc;g_pact=g_pcfg;g_pocc_dirty=true;
    OpenPoints();CHECK(g_peditor);
    PointsClick("Tab0");g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.TakenEnd0"))>=0 && RegFind(UIS("N.TakenEnd2"))>=0);
    PointsClick("TakenEnd1");CHECK(g_pedit.taken_end==1 && g_pact.taken_end==1 && g_pedit.taken_show==0);
    PointsClick("Taken1");CHECK(g_pedit.taken_show==1 && g_pedit.taken_end==1);PointsClick("Taken0");
    g_ui_dirty=true;BuildUI();ObjectSetString(0,UIS("N.Days"),OBJPROP_TEXT,"150");PEndEdit(UIS("N.Days"));CHECK(g_pedit.days_back==120);
    ObjectSetString(0,UIS("N.Days"),OBJPROP_TEXT,"120");PEndEdit(UIS("N.Days"));
    PointsClick("Tab1");g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.Bold"))>=0);PointsClick("Bold");CHECK(g_pedit.label_bold && g_pact.label_bold);
    PointsClick("Tab3");g_ppage=3;g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("N.P64_26"))>=0 && RegFind(UIS("N.P128_26"))>=0 && RegFind(UIS("N.P64_29"))>=0 && RegFind(UIS("N.P64_9"))<0);
    PointsClick("P64_26");CHECK((g_pedit.rows[25].parts&FPPP_Q)!=0 && (g_pedit.rows[25].parts&FPPP_E)==0);
    PointsClick("P128_26");CHECK((g_pedit.rows[25].parts&FPPP_E)!=0);
    PointsClick("Ends26");CHECK(g_popup==23 && g_popup_items==7);DropdownChoice(2);ClosePopup();CHECK(g_pedit.rows[25].ends==3);
    PointsClick("Ends26");DropdownChoice(3);ClosePopup();CHECK(g_pedit.rows[25].ends==4);
    PointsClick("Ends26");DropdownChoice(1);ClosePopup();CHECK(g_pedit.rows[25].ends==1);
    PointsClick("More26");CHECK(g_popup==16 && RegFind(Obj("Q.B1"))>=0);PPPopupClick(Obj("Q.B1"));CHECK(g_pedit.rows[25].bold==1);
    ClosePopup();BuildUI();CHECK(g_popup==16);PPPopupClick(Obj("Q.B2"));CHECK(g_pedit.rows[25].bold==2);
    ClosePopup();BuildUI();PPPopupClick(Obj("Q.Done"));
    PointsClick("OK");CHECK(!g_peditor);
    {FPPointConfig back;CHECK(FPPReadFile("mem68.points",back) && back.taken_end==1 && back.label_bold && back.days_back==120 && back.rows[25].bold==2
                              && back.rows[25].ends==1 && (back.rows[25].parts&(FPPP_Q|FPPP_E))==(FPPP_Q|FPPP_E));}
    g_count=0;g_selected=-1;g_zact.enabled=true;g_zcfg.enabled=true;g_first_bar=0;g_m1_from=0;
   }

   // ==== 1.69: zones 120 days back; ray forward; a price point's end dragged by hand;
   // the sessions' short names on the chart
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_first_bar=0;
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem69.pts";g_disk.erase("mem69.pts");g_pocc_n=0;
    long dfri=FPDaysFromCivil(2026,11,13),dmon=dfri+3,dtue=dfri+4;
    FPPointConfig pc;FPPDefaults(pc);
    int lon=FindRow(pc,"London"),asia=FindRow(pc,"Asia"),nys=FindRow(pc,"New York"),fvg=FindRow(pc,"NY FPFVG AM");
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);

    // ---- the sessions' names on the chart: AS, LN, NY (the table keeps the full names)
    CHECK(pc.rows[asia].name=="Asia" && pc.rows[asia].sname=="AS" && pc.rows[lon].sname=="LN" && pc.rows[nys].sname=="NY" && pc.rows[fvg].sname=="");
    CHECK(pc.rows[lon].hname=="LNH" && pc.rows[lon].lname=="LNL" && pc.rows[asia].hname=="ASH" && pc.rows[nys].hname=="NYH");
    CHECK(FPPPartName(pc.rows[asia],2)=="AS CE" && FPPPartName(pc.rows[nys],7)=="NY 75%" && FPPPartName(pc.rows[fvg],3)=="NY FPFVG AM");
    {FPPoint p=pc.rows[lon];p.hname="";p.lname="";CHECK(FPPPartName(p,0)=="LN high" && FPPPartName(p,1)=="LN low");}
    // A 1.67 or 1.68 file still named as the defaults were takes the short names; changed names stay.
    {FPPointConfig old=pc;old.rows[asia].sname="";old.rows[nys].sname="";old.rows[lon].sname="";old.rows[lon].hname="LSH";old.rows[lon].lname="LSL";
     int o2=FindRow(old,"New York");old.rows[o2].hname="NYHi";
     int ld=FindRow(old,"London Close");old.rows[ld].name="London Close";
     WritePointsV1("v1s.points",old,0);
     FPPointConfig r;CHECK(FPPReadFile("v1s.points",r));
     CHECK(r.rows[asia].sname=="AS" && r.rows[lon].sname=="LN" && r.rows[lon].hname=="LNH" && r.rows[lon].lname=="LNL" && r.rows[nys].sname=="NY" && r.rows[nys].hname=="NYHi");
     CHECK(r.rows[ld].sname=="" && r.rows[asia].name=="Asia");}
    {FPPointConfig old=pc;old.rows[lon].sname="";old.rows[lon].hname="LSH";old.rows[lon].lname="Lo";old.rows[asia].sname="";old.rows[asia].bold=1;
     old.taken_end=2;WritePointsV1("v2s.points",old,0,2);                                                         // as 1.68 wrote it
     FPPointConfig r;CHECK(FPPReadFile("v2s.points",r) && r.taken_end==2 && r.rows[asia].bold==1);
     CHECK(r.rows[lon].sname=="LN" && r.rows[lon].hname=="LNH" && r.rows[lon].lname=="Lo" && r.rows[asia].sname=="AS" && r.rows[nys].sname=="NY");}
    {FPPointConfig c=pc;c.rows[lon].sname="LDN";c.rows[asia].sname="";CHECK(FPPWriteFile("t69.points",c));
     FPPointConfig r;CHECK(FPPReadFile("t69.points",r) && r.rows[lon].sname=="LDN" && r.rows[asia].sname=="");}   // schema 3: kept as set, also empty
    g_pcfg=pc;g_pcfg.days_back=3;g_pcfg.rows[lon].parts|=FPPP_CE;g_pcfg.rows[fvg].enabled=true;g_pact=g_pcfg;g_pocc_dirty=true;
    for(int f=0;f<40;f++){g_dirty=true;Render();}
    CHECK(LabelWith("LNH")>=0 && LabelWith("LN CE")>=0 && LabelWith("London")<0 && LabelWith("LSH")<0);
    int l=OccOf(lon,dtue),fv=OccOf(fvg,dtue);
    CHECK(l>=0 && fv>=0);

    // ---- ray forward: to the right edge, taken or not, this line only
    CHECK(PPPress(500,285) && g_psel_part==0);g_dirty=true;Render();g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("X.RayF"))>=0 && RegFind(UIS("X.Reset"))<0);
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==785);}
    PPChipClick("RayF");g_dirty=true;Render();
    {int k=LineOf(l,0),k1=LineOf(l,1);CHECK(k>=0 && g_ppline[k].x1==999 && g_ppline[k].taken && k1>=0 && g_ppline[k1].x1==999);}   // (its low is untaken anyway)
    CHECK(g_pflag_n==1 && g_pflags[0].part==0 && g_pflags[0].flags==8 && g_pflags[0].end==0);
    PPSetFlags(g_pact.rows[lon].uid,dtue,1,1,0);g_dirty=true;Render();                                            // its low rayed back too: stored apart
    {int k=LineOf(l,0),k1=LineOf(l,1);CHECK(g_pflag_n==2 && k>=0 && g_ppline[k].x1==999 && g_ppline[k].x0>0 && k1>=0 && g_ppline[k1].x0<0);}
    PPSetFlags(g_pact.rows[lon].uid,dtue,1,0,0);CHECK(g_pflag_n==1 && g_pflags[0].part==0 && g_pflags[0].flags==8);
    {MQLArr<string> lines;color accent=clrNONE;PPTip(l,0,lines,accent);std::vector<string> v(lines.v.begin(),lines.v.end());CHECK(PPHasLine(v,"Rayed forward to the right edge"));}
    g_pact.taken_show=1;g_psel_uid=0;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==999);}  // extended: shown even with taken levels hidden
    g_pact.taken_show=0;CHECK(PPPress(500,285));g_dirty=true;Render();
    PPChipClick("RayF");g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==785 && g_pflag_n==0);}

    // ---- drag the selected line's right end (grip at the end): to the right, back, never before it starts
    {int gx=0,gy0=0,gy1=0;CHECK(PPSelEnd(gx,gy0,gy1) && gx==785 && gy0==285);}
    CHECK(!PPDragBegin(700,285) && !g_ppdrag && !PPDragBegin(785,292) && !PPDragBegin(785,278));                  // not on the grip
    g_popup=4;CHECK(!PPDragBegin(785,285) && !g_ppdrag);g_popup=0;                                                // not while a popup is open
    g_hidden=true;CHECK(!PPDragBegin(785,285) && !g_ppdrag);g_hidden=false;                                       // nor with the tool hidden
    CHECK(PPDragBegin(786,287) && g_ppdrag);PPDragMove(788,287);CHECK(g_pocc[l].pend[0]==0);                       // a plain click moves nothing
    PPDragEnd();CHECK(!g_ppdrag && g_pflag_n==0);
    CHECK(PPDragBegin(785,285));PPDragMove(900,285);g_dirty=true;Render();
    {int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==900 && g_pocc[l].pend[0]==SV(2026,11,17,15,0));}
    PPDragEnd();CHECK(g_pflag_n==1 && g_pflags[0].part==0 && g_pflags[0].end==SV(2026,11,17,15,0) && g_disk.count("mem69.pts")==1);
    g_rec=true;g_rects.clear();g_dirty=true;Render();g_rec=false;
    {bool grip=false;for(auto& q:g_rects)if(!q.fill && q.x0==896 && q.y0==281 && q.x1==904 && q.y1==289)grip=true;CHECK(grip);}   // the grip, at its new end
    g_pact.taken_show=1;g_psel_uid=0;g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==900);}  // extended: shown with taken levels hidden
    g_pact.taken_show=0;CHECK(PPPress(500,285));g_dirty=true;Render();
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.Reset"))>=0 && HitUI(g_pchip_x+U(266),g_pchip_y+5));
    {MQLArr<string> lines;color accent=clrNONE;PPTip(l,0,lines,accent);std::vector<string> v(lines.v.begin(),lines.v.end());CHECK(PPHasLine(v,"Extended by hand to Tue 22:00"));}
    {int k=LineOf(l,1);CHECK(k>=0 && g_ppline[k].x1==999);}                                                       // its low: as it was
    CHECK(PPDragBegin(900,285));PPDragMove(100,285);CHECK(g_pocc[l].pend[0]==SV(2026,11,17,5,13));                 // not before the candle it starts from
    {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}                                 // Esc: back to 15:00
    CHECK(!g_ppdrag && g_pocc[l].pend[0]==SV(2026,11,17,15,0) && g_psel_uid!=0);
    PPLoadFlags();CHECK(g_pflag_n==1 && g_pflags[0].end==SV(2026,11,17,15,0));                                    // stored with the chart
    g_pocc_dirty=true;g_dirty=true;Render();l=OccOf(lon,dtue);{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==900);}   // and kept through a rebuild
    PPChipClick("RayF");CHECK(g_pocc[l].pend[0]==0 && (g_pocc[l].pflags[0]&8)!=0);                               // ray forward replaces the end
    CHECK(PPPress(500,285));g_dirty=true;Render();CHECK(PPDragBegin(999,285));PPDragMove(950,285);PPDragEnd();
    CHECK((g_pocc[l].pflags[0]&8)==0 && g_pocc[l].pend[0]==SV(2026,11,17,15,50));                                // ... and a dragged end replaces ray forward
    PPChipClick("Reset");g_dirty=true;Render();{int k=LineOf(l,0);CHECK(k>=0 && g_ppline[k].x1==785 && g_pflag_n==0);}
    // The same with the mouse: press the grip, drag, release.
    CHECK(PPPress(500,285));g_dirty=true;Render();
    BeginMouse(785,285);CHECK(g_ppdrag);MoveMouse(840,285);CHECK(g_ppdrag && g_pocc[l].pend[0]==SV(2026,11,17,14,0));   // follows while dragging
    EndMouse(845,285);CHECK(!g_ppdrag && g_pocc[l].pend[0]==SV(2026,11,17,14,5));
    PPChipClick("Reset");
    // A zone: the whole zone (its box and lines) extends together.
    g_psel_uid=0;g_dirty=true;Render();
    {int occ=-1,part=-1;CHECK(FindPPAt(660,297,occ,part) && occ==fv);}
    CHECK(PPPress(660,297) && PPSelTarget()==3);g_dirty=true;Render();
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;int k=LineOf(fv,2);
     CHECK(g_psel_part!=3 && b>=0 && g_ppbox[b].alpha==255 && k>=0 && g_ppline[k].sel);}                          // clicked on a line: the whole zone selected
    PPChipClick("RayF");g_dirty=true;Render();
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;int k=LineOf(fv,2);CHECK(b>=0 && g_ppbox[b].x1==999 && k>=0 && g_ppline[k].x1==999);}
    PPChipClick("RayF");g_dirty=true;Render();CHECK(g_pflag_n==0);
    {int gx=0,gy0=0,gy1=0;CHECK(PPSelEnd(gx,gy0,gy1) && gx==750 && gy0==295 && gy1==300);}
    CHECK(PPDragBegin(750,298));PPDragMove(870,298);PPDragEnd();g_dirty=true;Render();
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b>=0 && g_ppbox[b].x1==870);
     int k=LineOf(fv,2);CHECK(k>=0 && g_ppline[k].x1==870);}
    CHECK(g_pflag_n==1 && g_pflags[0].part==3);
    g_psel_uid=0;g_pact.taken_show=1;g_dirty=true;Render();
    {int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b>=0 && g_ppbox[b].x1==870);}           // extended: shown with taken levels hidden
    g_pact.taken_show=0;CHECK(PPPress(660,297));g_dirty=true;Render();
    PPChipClick("Hide");g_dirty=true;Render();{int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==fv)b=k;CHECK(b<0 && LineOf(fv,2)<0);}
    PPShowHidden(g_pact.rows[fvg].uid);CHECK(g_pflag_n==1 && g_pflags[0].flags==0 && g_pflags[0].end>0);         // shown again, still extended
    PPSetFlags(g_pact.rows[fvg].uid,dtue,3,0,0);CHECK(g_pflag_n==0);
    // A window's range box can be extended too.
    {g_pact.rows[lon].parts|=FPPP_BOX;g_dirty=true;Render();
     int b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==l)b=k;CHECK(b>=0 && g_ppbox[b].x1==720);
     PPSetFlags(g_pact.rows[lon].uid,dtue,3,8,0);g_dirty=true;Render();
     b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==l)b=k;CHECK(b>=0 && g_ppbox[b].x1==999 && LineOf(l,0)>=0 && g_ppline[LineOf(l,0)].x1==785);
     PPSetFlags(g_pact.rows[lon].uid,dtue,3,1,SV(2026,11,17,15,0));g_dirty=true;Render();                         // rayed back, ended by hand
     b=-1;for(int k=0;k<g_ppbox_n;k++)if(g_ppbox[k].occ==l)b=k;CHECK(b>=0 && g_ppbox[b].x1==900 && g_pp_first_x<0 && g_ppbox[b].x0==g_pp_first_x);
     PPSetFlags(g_pact.rows[lon].uid,dtue,3,0,0);g_pact.rows[lon].parts&=~FPPP_BOX;}

    // ---- flags saved by 1.67 and 1.68 (whole occurrences) still apply
    {int f=FileOpen("old.pts",FILE_WRITE|FILE_BIN,'\t',0);
     FileWriteInteger(f,FPP_FLAGS_MAGIC,4);FileWriteInteger(f,1,4);
     FileWriteInteger(f,(int)g_pact.rows[lon].uid,4);FileWriteLong(f,dtue);FileWriteInteger(f,1,4);
     FileWriteInteger(f,FPP_FLAGS_END,4);FileClose(f);
     g_pflag_store="old.pts";PPLoadFlags();
     CHECK(g_pflag_n==1 && g_pflags[0].part==-1 && g_pflags[0].flags==1 && g_pflags[0].end==0);
     g_pocc_dirty=true;g_first_bar=SV(2026,11,16,0,0);g_dirty=true;Render();l=OccOf(lon,dtue);
     CHECK(g_ppline[LineOf(l,0)].x0==-1440 && g_ppline[LineOf(l,1)].x0==-1440);                                    // the whole day rayed back, as in 1.68
     PPSetFlags(g_pact.rows[lon].uid,dtue,-1,4,0);g_dirty=true;Render();CHECK(LineOf(l,0)<0 && LineOf(l,1)<0);       // and hidden as a whole
     g_pflag_store="mem69.pts";PPSetFlags(g_pact.rows[lon].uid,dtue,-1,0,0);g_first_bar=0;}
    {int f=FileOpen("bad.pts",FILE_WRITE|FILE_BIN,'\t',0);                                                         // a damaged file: not loaded
     FileWriteInteger(f,FPP_FLAGS2_MAGIC,4);FileWriteInteger(f,1,4);
     FileWriteInteger(f,(int)g_pact.rows[lon].uid,4);FileWriteLong(f,dtue);FileWriteInteger(f,FPP_PARTS,4);FileWriteInteger(f,1,4);FileWriteLong(f,0);
     FileWriteInteger(f,FPP_FLAGS2_END,4);FileClose(f);
     g_pflag_store="bad.pts";PPLoadFlags();CHECK(g_pflag_n==0);g_pflag_store="mem69.pts";PPLoadFlags();CHECK(g_pflag_n==0);}

    // ---- zones: 120 days back; their ranges from M5 where the M1 history ends
    {
     FPZoneConfig zc;FPZoneDefaults(zc,false);zc.broker_mode=1;zc.days_back=120;
     CHECK(FPZWriteFile("z120.zones",zc));{FPZoneConfig r;CHECK(FPZReadFile("z120.zones",r) && r.days_back==120);}
     zc.days_back=121;CHECK(!FPZWriteFile("zbad.zones",zc));zc.days_back=120;
     g_zact=zc;g_zact.enabled=true;ZonesBuild();
     long td0=FPTradingDay(FPServerToNY((long)g_test_now,g_zmode,g_zgmt));long oldest=td0;
     for(int i=0;i<g_zocc_n;i++)if(g_zocc[i].day<oldest)oldest=g_zocc[i].day;
     CHECK(td0-oldest==119);                                                                                         // 120 days, as set
     g_zcfg=zc;OpenZones();g_ztab=0;g_ui_dirty=true;BuildUI();
     ObjectSetString(0,UIS("Z.Days"),OBJPROP_TEXT,"150");ZEndEdit(UIS("Z.Days"));CHECK(g_zedit.days_back==120);
     ObjectSetString(0,UIS("Z.Days"),OBJPROP_TEXT,"90");ZEndEdit(UIS("Z.Days"));CHECK(g_zedit.days_back==90);
     CloseZones();
     g_m1_from=SV(2026,11,16,0,0);
     g_zact.days_back=10;ZonesBuild();
     int lk=FindZone(g_zact,"London"),i=-1;
     for(int k=0;k<g_zocc_n;k++)if(g_zocc[k].zone==lk && g_zocc[k].day==(int)dfri)i=k;
     CHECK(i>=0 && ZoneData(i,g_test_now) && g_zocc[i].state==1 && g_zocc[i].hi==1.1001);                          // Friday's London from M5
     // ... and where it was taken, for a zone whose week after it has no M1
     {datetime keep=g_test_now;g_test_now=SV(2026,11,26,14,0);PPMakeBars(g_test_now);g_m1_from=SV(2026,11,23,0,0);
      g_zact.days_back=15;ZonesBuild();
      int j=-1;for(int k=0;k<g_zocc_n;k++)if(g_zocc[k].zone==lk && g_zocc[k].day==(int)dfri)j=k;
      CHECK(j>=0 && ZoneData(j,g_test_now) && g_zocc[j].hi==1.1001);
      ZoneExtend(j,g_test_now);CHECK(g_zocc[j].hi_taken==SV(2026,11,16,10,20) && g_zocc[j].lo_taken==SV(2026,11,15,18,0));
      g_test_now=keep;PPMakeBars(g_test_now);}
     g_m1_from=0;g_zact.enabled=false;
    }
    g_count=0;g_selected=-1;g_zact.enabled=true;g_zcfg.enabled=true;g_first_bar=0;g_m1_from=0;g_psel_uid=0;
   }

   // ==== 1.70: settings shared with other terminals through MetaTrader's Common folder
   {
    const string common="<Common>\\",shared=common+"FibonacciPro\\FibonacciPro.settings",presets="FibonacciPro\\Presets\\";
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_test_now=SV(2026,11,26,14,5);g_share_parts=15;g_share_clock=true;
    for(auto it=g_disk.begin();it!=g_disk.end();)if(it->first.rfind(presets,0)==0 || it->first.rfind(common,0)==0)it=g_disk.erase(it);else ++it;
    // Account A of the first terminal: its settings, three presets, and files that are never shared.
    g_zstore="FibonacciPro\\A_1_Main.zones";g_pstore="FibonacciPro\\A_1_Main.points";g_rstore="FibonacciPro\\A_1.risk";g_last_store="FibonacciPro\\A_1_Main.last.fpp";
    for(const string& f:{g_zstore,g_pstore,g_rstore,g_last_store})g_disk.erase(f);
    FPZoneDefaults(g_zcfg,false);g_zcfg.days_back=33;g_zcfg.broker_mode=2;g_zcfg.broker_gmt=3;CHECK(SaveZones());
    FPPDefaults(g_pcfg);g_pcfg.days_back=17;int lon=FindRow(g_pcfg,"London");g_pcfg.rows[lon].sname="LDN";CHECK(SavePoints());
    FPRDefaults(g_rcfg);g_rcfg.mode=1;g_rcfg.percent=0.75;g_rcfg.targets="2 3";CHECK(SaveRisk());
    FPSetup style;FPFactoryStyle(FPK_KR,style);style.base_color=(color)0x112233;CHECK(WritePreset(g_last_store,style));
    FPSetup mine;FPFactoryStyle(FPK_FVG,mine);mine.base_color=(color)0x445566;CHECK(WritePreset(presets+"My fib.fpp",mine) && WritePreset(presets+"My fib.fpp",mine));
    {FPZoneConfig zp;FPZoneDefaults(zp,false);zp.days_back=44;CHECK(FPZWriteFile(presets+"My zones.fzp",zp));}
    {FPPointConfig pp;FPPDefaults(pp);pp.days_back=9;CHECK(FPPWriteFile(presets+"My points.fpt",pp));}
    g_disk[presets+"builtins.v1"]="x";g_disk[presets+"Half.fpp.tmp.7"]="x";g_disk[presets+"notes.txt"]="x";
    CHECK(g_disk.count(presets+"My fib.fpp.bak")==1);

    // ---- export: one file in the Common folder, its parts the bytes of their own files
    CHECK(FPSExport()==7 && g_disk.count(shared)==1 && g_disk.count(shared+".bak")==0);                           // 4 settings and 3 presets
    {bool left=false;for(auto& kv:g_disk)if(kv.first.rfind(common,0)==0 && kv.first.find(".tmp.")!=string::npos)left=true;CHECK(!left);}
    CHECK(g_share_msg=="Exported drawing style, zones, price points, risk, 3 presets." && g_status==g_share_msg);
    auto Entry=[&](const string& n)->string
      {for(int i=0;i<g_fps_n;i++)if(g_fps_names[i]==n)return string(g_fps_data.v.begin()+g_fps_start[i],g_fps_data.v.begin()+g_fps_start[i]+g_fps_size[i]);return "<none>";};
    CHECK(FPSLoad(FPS_FILE,FILE_COMMON)==1 && g_fps_n==7 && g_fps_version==FP_VERSION && g_fps_time==g_test_now);
    CHECK(Entry("zones")==g_disk[g_zstore] && Entry("points")==g_disk[g_pstore] && Entry("risk")==g_disk[g_rstore] && Entry("style")==g_disk[g_last_store]);
    CHECK(Entry("preset/My fib.fpp")==g_disk[presets+"My fib.fpp"] && Entry("preset/My zones.fzp")==g_disk[presets+"My zones.fzp"] && Entry("preset/My points.fpt")==g_disk[presets+"My points.fpt"]);
    CHECK(Entry("preset/builtins.v1")=="<none>" && Entry("preset/My fib.fpp.bak")=="<none>" && Entry("preset/Half.fpp.tmp.7")=="<none>" && Entry("preset/notes.txt")=="<none>");
    string ez=Entry("zones"),ep=Entry("points"),ef=Entry("preset/My fib.fpp");
    {string first=g_disk[shared];g_zcfg.days_back=34;CHECK(SaveZones() && FPSExport()==7 && g_disk[shared+".bak"]==first && g_disk[shared]!=first);   // the previous one kept
     g_zcfg.days_back=33;CHECK(SaveZones() && FPSExport()==7);}
    string good=g_disk[shared];
    {string z=g_zstore,pt=g_pstore,r=g_rstore,l=g_last_store;                                                     // an account with nothing saved
     g_zstore="FibonacciPro\\none.zones";g_pstore="FibonacciPro\\none.points";g_rstore="FibonacciPro\\none.risk";g_last_store="FibonacciPro\\none.fpp";
     std::map<string,string> keep;for(auto it=g_disk.begin();it!=g_disk.end();)if(it->first.rfind(presets,0)==0){keep.insert(*it);it=g_disk.erase(it);}else ++it;
     CHECK(FPSExport()==0 && g_disk[shared]==good && g_share_msg.find("Nothing to export")==0);
     for(auto& kv:keep)g_disk.insert(kv);g_zstore=z;g_pstore=pt;g_rstore=r;g_last_store=l;}

    // ---- import, on account B of another terminal: its own settings, presets and broker clock
    for(auto it=g_disk.begin();it!=g_disk.end();)if(it->first.rfind(presets,0)==0)it=g_disk.erase(it);else ++it;
    g_zstore="FibonacciPro\\B_2_Main.zones";g_pstore="FibonacciPro\\B_2_Main.points";g_rstore="FibonacciPro\\B_2.risk";g_last_store="FibonacciPro\\B_2_Main.last.fpp";
    for(const string& f:{g_zstore,g_pstore,g_rstore,g_last_store})g_disk.erase(f);
    FPZoneDefaults(g_zcfg,false);g_zcfg.broker_mode=4;g_zcfg.broker_gmt=-5;g_zact=g_zcfg;FPPDefaults(g_pcfg);g_pact=g_pcfg;FPRDefaults(g_rcfg);
    FPSetup theirs;FPFactoryStyle(FPK_OB,theirs);CHECK(WritePreset(presets+"My fib.fpp",theirs) && WritePreset(presets+"Other.fpp",theirs));
    g_has_last_config=false;
    CHECK(FPSOffer());                                                                                              // nothing saved yet, and a shared file
    g_zocc_dirty=false;g_pocc_dirty=false;
    CHECK(FPSImport());
    CHECK(g_zcfg.days_back==33 && g_zcfg.broker_mode==4 && g_zcfg.broker_gmt==-5 && g_zact.days_back==33 && g_zocc_dirty);  // its own broker clock kept
    {FPZoneConfig r;CHECK(FPZReadFile(g_zstore,r) && r.days_back==33 && r.broker_mode==4 && r.broker_gmt==-5);}
    CHECK(g_pcfg.days_back==17 && g_pact.days_back==17 && g_pcfg.rows[lon].sname=="LDN" && g_pocc_dirty && g_disk.count(g_pstore)==1);
    CHECK(g_rcfg.mode==1 && g_rcfg.percent==0.75 && g_rcfg.targets=="2 3" && g_disk.count(g_rstore)==1);
    {FPSetup r;CHECK(g_has_last_config && SameConfig(g_last_config,style) && ReadPreset(g_last_store,r) && SameConfig(r,style));}
    {FPSetup r;CHECK(ReadPreset(presets+"My fib.fpp",r) && SameConfig(r,mine));                                    // the same name: replaced,
     FPSetup b;CHECK(ReadPreset(presets+"My fib.fpp.bak",b) && SameConfig(b,theirs));                                // the old one kept as .bak,
     CHECK(g_disk.count(presets+"Other.fpp")==1);}                                                                  // other presets kept
    {FPZoneConfig r;CHECK(FPZReadFile(presets+"My zones.fzp",r) && r.days_back==44);FPPointConfig q;CHECK(FPPReadFile(presets+"My points.fpt",q) && q.days_back==9);}
    CHECK(g_share_msg=="Imported drawing style, zones, price points, risk, 3 presets." && g_status==g_share_msg && !FPSOffer());
    {bool left=false;for(auto& kv:g_disk)if(kv.first.find("import.tmp")!=string::npos)left=true;CHECK(!left);}      // no temporary file left
    // Only the parts chosen; the file's broker clock when asked for.
    g_share_parts=FPS_ZONES;g_share_clock=false;g_pcfg.days_back=5;g_pact=g_pcfg;
    CHECK(FPSImport() && g_zcfg.broker_mode==2 && g_zcfg.broker_gmt==3 && g_pcfg.days_back==5 && g_share_msg=="Imported zones.");
    g_share_parts=FPS_POINTS|FPS_RISK;g_share_clock=true;g_rcfg.percent=1;g_zcfg.days_back=21;
    CHECK(FPSImport() && g_pcfg.days_back==17 && g_rcfg.percent==0.75 && g_zcfg.days_back==21 && g_share_msg=="Imported price points, risk.");
    g_share_parts=FPS_RISK;g_rcfg.percent=1;g_pcfg.days_back=5;
    CHECK(FPSImport() && g_rcfg.percent==0.75 && g_pcfg.days_back==5 && g_share_msg=="Imported risk.");              // risk alone
    g_share_parts=FPS_POINTS;g_rcfg.percent=1;
    CHECK(FPSImport() && g_rcfg.percent==1 && g_pcfg.days_back==17 && g_share_msg=="Imported price points.");         // price points alone
    g_rcfg.percent=0.75;
    g_share_parts=FPS_STYLES;g_pcfg.days_back=5;
    CHECK(FPSImport() && g_pcfg.days_back==5 && g_share_msg=="Imported drawing style, 3 presets.");
    g_share_parts=0;CHECK(!FPSImport() && g_share_msg=="Choose what to import first.");
    g_share_parts=15;
    // A missing, damaged or newer file changes nothing.
    g_pcfg.days_back=5;g_zcfg.days_back=21;
    g_disk[shared]=good.substr(0,good.size()-1);CHECK(!FPSImport() && g_share_msg.find("damaged")!=string::npos);
    g_disk[shared]=good+"x";CHECK(!FPSImport() && g_share_msg.find("damaged")!=string::npos);
    g_disk[shared]=good;g_disk[shared][0]^=1;CHECK(!FPSImport() && g_share_msg.find("damaged")!=string::npos);
    g_disk[shared]=good;g_disk[shared][good.size()-1]^=1;CHECK(!FPSImport() && g_share_msg.find("damaged")!=string::npos);   // its end mark
    g_disk[shared]=good;g_disk[shared][4]=2;CHECK(!FPSImport() && g_share_msg.find("newer")!=string::npos);
    g_disk.erase(shared);CHECK(!FPSImport() && g_share_msg.find("No shared settings file yet")==0);
    CHECK(g_pcfg.days_back==5 && g_zcfg.days_back==21);
    // A damaged part is skipped; a preset named like a path is never written; unknown parts are left alone.
    {auto Bundle=[&](const std::vector<std::pair<string,string>>& parts)
       {int f=FileOpen(FPS_FILE,FILE_WRITE|FILE_BIN|FILE_COMMON,'\t',0);
        FileWriteInteger(f,FPS_MAGIC,4);FileWriteInteger(f,FPS_SCHEMA,4);WText(f,"1.70");FileWriteLong(f,g_test_now);FileWriteInteger(f,(int)parts.size(),4);
        for(auto& q:parts){WText(f,q.first);FileWriteInteger(f,(int)q.second.size(),4);FileWriteString(f,q.second,(int)q.second.size());}
        FileWriteInteger(f,FPS_END,4);FileClose(f);};
     string zbad=ez;zbad[12]^=0x7F;
     Bundle({{"zones",zbad},{"points",ep},{"preset/..\\evil.fpp",ef},{"preset/x.exe",ef},{"preset/Bad.fpp","junk"},{"layout",ef}});
     CHECK(FPSImport() && g_zcfg.days_back==21 && g_pcfg.days_back==17);
     CHECK(g_share_msg=="Imported price points. Not imported, kept as they were: zones, 3 presets.");
     CHECK(g_disk.count("FibonacciPro\\evil.fpp")==0 && g_disk.count(presets+"..\\evil.fpp")==0 && g_disk.count(presets+"x.exe")==0 && g_disk.count(presets+"Bad.fpp")==0);
     Bundle({{"preset/Sub\\a.fpp",ef}});CHECK(!FPSImport() && g_share_msg=="Imported nothing. Not imported, kept as they were: 1 preset.");}
    g_disk[shared]=good;
    // Settings that can't be saved stay as they were (here: no longer the owner of this workspace).
    g_owner=false;g_zcfg.days_back=21;g_pcfg.days_back=5;g_rcfg.percent=1;
    CHECK(FPSImport() && g_zcfg.days_back==21 && g_pcfg.days_back==5 && g_rcfg.percent==1);
    CHECK(g_share_msg=="Imported drawing style, 3 presets. Not imported, kept as they were: zones, price points, risk.");
    g_owner=true;
    {std::map<string,string> keep;for(const string& f:{g_zstore,g_pstore,g_rstore,g_last_store}){keep[f]=g_disk[f];g_disk.erase(f);}
     CHECK(FPSOffer());
     for(auto& kv:keep){g_disk[kv.first]=kv.second;CHECK(!FPSOffer());g_disk.erase(kv.first);}                     // any one saved file: no offer
     for(auto& kv:keep)g_disk[kv.first]=kv.second;}

    // ---- the Share button and popup, on a chart drawn at its size that isn't resized meanwhile
    g_fake_chart_w=g_width;g_fake_chart_h=g_height;g_dirty=true;Render();
    g_ui_dirty=true;BuildUI();
    int sx=g_toolbar_x+U(FP_TOOLBAR_WIDTH-284)+5,sy=g_toolbar_y+U(5);
    CHECK(RegFind(UIS("T.Share"))>=0 && HitShareButton(sx,sy) && !HitShareButton(g_toolbar_x+U(FP_TOOLBAR_WIDTH-200),sy) && !HitPointsButton(sx,sy));
    BeginMouse(sx,sy);CHECK(!g_toolbar_drag);EndMouse(sx,sy);                                                       // a press on it doesn't move the toolbar
    g_zeditor=true;Click(UIS("T.Share"));CHECK(g_popup!=17 && g_status=="Close the Zones window first.");g_zeditor=false;
    g_peditor=true;Click(UIS("T.Share"));CHECK(g_popup!=17 && g_status=="Close the Price points window first.");g_peditor=false;
    g_reditor=true;Click(UIS("T.Share"));CHECK(g_popup!=17 && g_status=="Close the Risk window first.");g_reditor=false;
    g_editor=true;Click(UIS("T.Share"));CHECK(g_popup!=17 && g_status=="Finish or cancel Properties first.");g_editor=false;
    g_list=true;Click(UIS("T.Share"));
    CHECK(g_popup==17 && !g_list && RegFind(Obj("Q.Export"))>=0 && RegFind(Obj("Q.Import"))>=0 && HitUI(g_popup_x+5,g_popup_y+5) && g_popup_y>g_toolbar_y);
    // It stays open through the frames that follow the click, as the terminal runs them (the
    // release defers UI rebuilds by 32 ms, and a deferred rebuild closes popups).
    auto Frames=[&](int n){for(int k=0;k<n;k++){g_fake_ticks+=40;RefreshFrame();}};
    FinishPointer(sx,sy);Frames(5);
    CHECK(g_popup==17 && RegFind(Obj("Q.Export"))>=0 && RegFind(UIS("L.Search"))<0);
    CHECK(g_popup_y>=g_toolbar_y+U(FP_TOOLBAR_HEIGHT+2)+U(20));                                                    // below the status line
    Click(UIS("T.Share"));CHECK(g_popup==0);g_ui_dirty=true;                                                        // a rebuild already pending
    Click(UIS("T.Share"));FinishPointer(sx,sy);Frames(5);CHECK(g_popup==17 && RegFind(Obj("Q.Export"))>=0);
    // The folder box: its text can be selected and copied; anything typed into it is put back.
    ObjectSetString(0,Obj("Q.Path"),OBJPROP_TEXT,"typed");
    {long lp=0;double dp=0;string sp=Obj("Q.Path");OnChartEvent(CHARTEVENT_OBJECT_ENDEDIT,lp,dp,sp);}
    CHECK(g_popup==17 && g_texts[Obj("Q.Path")]==FPSFolder());
    // The same through the terminal's own events: the press, the button's click, the release, then frames.
    Click(Obj("Q.Done"));CHECK(g_popup==0);
    {long lp=sx;double dp=sy;string down="1",up="0",nm=UIS("T.Share");
     OnChartEvent(CHARTEVENT_MOUSE_MOVE,lp,dp,down);OnChartEvent(CHARTEVENT_OBJECT_CLICK,lp,dp,nm);OnChartEvent(CHARTEVENT_MOUSE_MOVE,lp,dp,up);
     Frames(5);CHECK(g_popup==17 && RegFind(Obj("Q.Export"))>=0 && !g_toolbar_drag);}
    CHECK(g_texts[Obj("Q.Path")]=="C:\\Users\\T\\AppData\\Roaming\\MetaQuotes\\Terminal\\Common\\Files\\FibonacciPro");
    CHECK(g_texts[Obj("Q.File")]=="Saved "+std::to_string(g_test_now)+" ("+string(FP_VERSION)+"): drawing style, zones, price points, risk, 3 presets");
    Click(Obj("Q.S8"));CHECK(g_share_parts==7 && g_popup==17);Click(Obj("Q.S8"));CHECK(g_share_parts==15);
    Click(Obj("Q.S1"));Click(Obj("Q.S2"));Click(Obj("Q.S4"));CHECK(g_share_parts==8);Click(Obj("Q.S1"));Click(Obj("Q.S2"));Click(Obj("Q.S4"));CHECK(g_share_parts==15);
    Click(Obj("Q.Clock"));CHECK(!g_share_clock);Click(Obj("Q.Clock"));CHECK(g_share_clock);
    // Import asks for a second click within 5 seconds before it replaces anything.
    g_pcfg.days_back=5;g_pact=g_pcfg;
    Click(Obj("Q.Import"));CHECK(g_pcfg.days_back==5 && g_share_msg.find("Click Import again")==0 && g_texts[Obj("Q.Import")]=="Click again");
    g_fake_ticks+=6000;Click(Obj("Q.Import"));CHECK(g_pcfg.days_back==5 && g_texts[Obj("Q.Import")]=="Click again");  // too late: it asks again
    Click(Obj("Q.Import"));CHECK(g_pcfg.days_back==17 && g_share_msg.find("Imported")==0 && g_texts[Obj("Q.Msg")]==g_share_msg && g_texts[Obj("Q.Import")]=="Import");
    Frames(5);CHECK(g_popup==17 && g_texts[Obj("Q.Msg")]==g_share_msg);                                          // still open after an import
    Click(Obj("Q.Export"));Frames(5);CHECK(g_popup==17 && g_share_msg.find("Exported ")==0);                         // and after an export
    g_pcfg.days_back=5;Click(Obj("Q.Import"));Click(Obj("Q.Clock"));Click(Obj("Q.Import"));                          // another click in between: it asks again
    CHECK(g_pcfg.days_back==5 && g_share_msg.find("Click Import again")==0);
    Click(Obj("Q.Clock"));g_pcfg.days_back=17;
    Click(Obj("Q.Export"));CHECK(g_share_msg.find("Exported ")==0 && g_popup==17);
    Click(Obj("Q.Done"));CHECK(g_popup==0 && RegFind(Obj("Q.Export"))<0);
    Click(UIS("T.Share"));CHECK(g_popup==17);Click(UIS("T.Share"));CHECK(g_popup==0);                               // the button closes it too,
    Click(UIS("T.Share"));BeginMouse(900,500);CHECK(g_popup==0);EndMouse(900,500);                                    // and so does a click on the chart

    // ---- at start-up, an account with nothing saved is told about the shared file
    {string z=g_zstore,pt=g_pstore,r=g_rstore,l=g_last_store,st=g_store,ws=g_ws_prefix,al=g_alive;int w=g_width,h=g_height;
     g_zstore="FibonacciPro\\C_3_Main.zones";g_pstore="FibonacciPro\\C_3_Main.points";g_rstore="FibonacciPro\\C_3.risk";g_last_store="FibonacciPro\\C_3_Main.last.fpp";
     g_store="FibonacciPro\\C_3_EURUSD_Main_7.bin";g_ws_prefix="FP5.T170.";g_alive=g_ws_prefix+"Alive";
     g_owner=false;g_file_lock=INVALID_HANDLE;
     CHECK(TryAcquire()==0 && g_owner && g_status=="Settings from another terminal are ready: Share, then Import, to use them here.");
     g_owner=false;FileClose(g_file_lock);g_file_lock=INVALID_HANDLE;g_disk.erase(shared);
     CHECK(TryAcquire()==0 && g_owner && g_status.find("Panel: ")==0);                                              // no shared file: the usual message
     g_owner=false;FileClose(g_file_lock);g_file_lock=INVALID_HANDLE;g_disk[shared]=good;g_disk[g_zstore]=g_disk[z];
     CHECK(TryAcquire()==0 && g_owner && g_status.find("Panel: ")==0);                                              // something saved: the usual message
     FileClose(g_file_lock);g_file_lock=INVALID_HANDLE;
     g_zstore=z;g_pstore=pt;g_rstore=r;g_last_store=l;g_store=st;g_ws_prefix=ws;g_alive=al;g_width=w;g_height=h;g_owner=true;}
   }

   // ==== 1.71.01: zones -- where their lines end (until taken, end of day or week, cast forward)
   {
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_view_scale=2;g_view_max=1.2;g_cull_ok=false;
    long t16=FPDaysFromCivil(2026,11,16),t17=t16+1;
    // ---- settings: identities, the new fields, limits, and files from 1.71 (schema 2)
    FPZoneConfig zc;FPZoneDefaults(zc,false);
    {bool ok=true;for(int i=0;i<zc.count;i++){if(zc.zones[i].uid==0)ok=false;for(int j=0;j<i;j++)if(zc.zones[i].uid==zc.zones[j].uid)ok=false;}CHECK(ok);}
    int ak=FindZone(zc,"Asian KZ"),lz=FindZone(zc,"London KZ");
    CHECK(zc.zones[ak].ends==1 && zc.zones[lz].ends==0 && zc.zones[lz].cast==5 && FPZ_SCHEMA==3);
    zc.zones[lz].ends=4;zc.zones[lz].cast=2;zc.zones[lz].open_line=3;
    CHECK(FPZWriteFile("e3.zones",zc));
    {FPZoneConfig r;CHECK(FPZReadFile("e3.zones",r) && r.zones[lz].ends==4 && r.zones[lz].cast==2 && r.zones[lz].open_line==3 && r.zones[lz].uid==zc.zones[lz].uid && r.zones[ak].ends==1);}
    {FPZoneConfig b=zc;b.zones[lz].ends=6;CHECK(!FPZWriteFile("bad.zones",b));
     b=zc;b.zones[lz].cast=0;CHECK(!FPZWriteFile("bad.zones",b));b=zc;b.zones[lz].cast=61;CHECK(!FPZWriteFile("bad.zones",b));
     b=zc;b.zones[lz].open_line=6;CHECK(!FPZWriteFile("bad.zones",b));
     b=zc;b.zones[lz].uid=b.zones[ak].uid;CHECK(!FPZWriteFile("bad.zones",b));b=zc;b.zones[lz].uid=0;CHECK(!FPZWriteFile("bad.zones",b));
     b=zc;b.zones[lz].cast=60;b.zones[lz].open_line=4;CHECK(FPZWriteFile("ok.zones",b));}
    {int f=FileOpen("v2.zones",FILE_WRITE|FILE_BIN,'\t',0);                                                        // as 1.71 wrote it
     FileWriteInteger(f,FPZ_MAGIC,4);FileWriteInteger(f,2,4);FileWriteInteger(f,1|2|4|32|64|128|256|512|1024,4);
     for(int g=0;g<FPZ_GROUPS;g++)FileWriteInteger(f,1|(11<<1),4);
     int head[]={10,62,0,2,0,8,11,0,2};for(int k=0;k<9;k++)FileWriteInteger(f,head[k],4);
     for(int z=0;z<2;z++)
       {
        WText(f,z==0?"Old KZ":"Old session");
        int v[]={120,300,2,1,(int)clrDodgerBlue,1,4,0,6,16,45,1,2,0};for(int k=0;k<14;k++)FileWriteInteger(f,v[k],4);
        FileWriteInteger(f,z==0?(1|4|8|32):(1|4),4);                                                                // the first: extended until taken
       }
     FileWriteInteger(f,FPZ_END,4);FileClose(f);
     FPZoneConfig r;CHECK(FPZReadFile("v2.zones",r) && r.count==2 && r.zones[0].ends==1 && r.zones[1].ends==0 && r.zones[0].cast==5);
     CHECK(r.zones[0].uid==1 && r.zones[1].uid==2 && r.zones[0].open_line==2 && r.zones[0].midline);}
    // A zone added in the window gets an identity of its own.
    g_zcfg=zc;OpenZones();{int n=g_zedit.count;ZonesClick("Add");CHECK(g_zedit.count==n+1 && g_zedit.zones[n].uid>0 && g_zedit.zones[n].uid==FPZNewUid(g_zedit)-1);}
    // ---- the options popup: where the high, low and 50% lines and the opening line end; cast forward days
    ZoneMorePopup(lz);CHECK(g_popup==15);
    ZonePopupClick(Obj("Q.Ends2"));CHECK(g_zedit.zones[lz].ends==2);ZonePopupClick(Obj("Q.Ends4"));CHECK(g_zedit.zones[lz].ends==4);
    ZonePopupClick(Obj("Q.Ends0"));CHECK(g_zedit.zones[lz].ends==0);
    ZonePopupClick(Obj("Q.Open4"));CHECK(g_zedit.zones[lz].open_line==4);ZonePopupClick(Obj("Q.Open3"));CHECK(g_zedit.zones[lz].open_line==3);
    ZonePopupClick(Obj("Q.CastUp"));CHECK(g_zedit.zones[lz].cast==3);ZonePopupClick(Obj("Q.CastDn"));ZonePopupClick(Obj("Q.CastDn"));CHECK(g_zedit.zones[lz].cast==1);
    ZonePopupClick(Obj("Q.CastDn"));CHECK(g_zedit.zones[lz].cast==1);                                                // at least one day
    g_zedit.zones[lz].cast=60;ZonePopupClick(Obj("Q.CastUp"));CHECK(g_zedit.zones[lz].cast==60);                     // at most 60
    CHECK(g_texts[Obj("Q.CV")]=="60 trading days past the zone's day");
    ClosePopup();CloseZones();
    // ---- end times: the zone's trading day, its week, N trading days later (weekends skipped)
    g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=3;ZoneResolveBroker();
    g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);ZonesBuild();
    int i=-1,a=-1;for(int k=0;k<g_zocc_n;k++){if(g_zocc[k].zone==lz && g_zocc[k].day==(int)t16)i=k;if(g_zocc[k].zone==ak && g_zocc[k].day==(int)t17)a=k;}
    CHECK(i>=0 && a>=0);
    CHECK(ZoneModeEnd(i,2)==(datetime)FPNYToServer(NY(2026,11,16,17,0),1,2) && ZoneModeEnd(i,3)==(datetime)FPNYToServer(NY(2026,11,20,17,0),1,2));
    g_zact.zones[lz].cast=1;CHECK(ZoneModeEnd(i,4)==(datetime)FPNYToServer(NY(2026,11,17,17,0),1,2));
    g_zact.zones[lz].cast=5;CHECK(ZoneModeEnd(i,4)==(datetime)FPNYToServer(NY(2026,11,23,17,0),1,2));             // over the weekend: Monday
    CHECK(ZoneModeEnd(i,0)==g_zocc[i].te && ZoneModeEnd(i,1)==g_zocc[i].te);
    CHECK(ZoneModeEnd(a,2)==(datetime)FPNYToServer(NY(2026,11,17,17,0),1,2));                                      // Monday 20:00 belongs to Tuesday
    // ---- drawing and hover: the lines past the zone, to where they end
    MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
    g_xy_t0=FPNYToServer(NY(2026,11,16,2,0),1,2);                                                                    // London KZ starts at x 0
    g_zact.zones[lz].box=true;g_zact.zones[lz].midline=true;g_zact.zones[lz].ends=2;g_zact.zones[lz].open_line=0;
    g_zocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
    auto VisOf=[&](int zone,long day){for(int q=0;q<g_zvis_n;q++){int o=g_zvis[q].occ;if(g_zocc[o].zone==zone && g_zocc[o].day==(int)day)return q;}return -1;};
    int v=VisOf(lz,t16);CHECK(v>=0);
    if(v>=0)
      {
       int o=g_zvis[v].occ,x1=g_zvis[v].x1,yh=g_zvis[v].yh,yl=g_zvis[v].yl,ym=(yh+yl)/2,ex=0,occ=-1,kind=-1;
       ZoneX(FPNYToServer(NY(2026,11,16,17,0),1,2),ex);
       CHECK(g_zocc[o].state==1 && g_zvis[v].xh==ex && g_zvis[v].xl==ex && g_zvis[v].xm==ex && ex>x1);
       CHECK(FindZoneAt(x1+50,yh,occ,kind) && occ==o && kind==5);
       CHECK(FindZoneAt(x1+50,yl,occ,kind) && occ==o && kind==6);
       CHECK(FindZoneAt(x1+50,ym,occ,kind) && occ==o && kind==8);
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       CHECK(RowPieces(ym,x1+2,ex-2)>3 && RowPieces(yh,x1+2,ex-2)>3 && RowPieces(yl,x1+2,ex-2)>3);                  // dotted to the end of the day
       CHECK(!FindZoneAt(ex+20,yh,occ,kind) || kind!=5);                                                            // past its end
       MQLArr<string> lines;color accent=clrNONE;ZoneTip(o,8,lines,accent);
       std::vector<string> vl(lines.v.begin(),lines.v.end());
       CHECK(vl[1]=="50% line, extended" && PPHasLine(vl,"Runs\tTo the end of the day") && PPHasLine(vl,"High\t"+DoubleToString(g_zocc[o].hi,_Digits)));
       g_zact.zones[lz].ends=4;g_zact.zones[lz].cast=1;g_dirty=true;Render();
       ZoneX(FPNYToServer(NY(2026,11,17,17,0),1,2),ex);CHECK(g_zvis[v].xh==ex && g_zvis[v].xm==ex);
       ZoneTip(o,5,lines,accent);std::vector<string> v5(lines.v.begin(),lines.v.end());
       CHECK(PPHasLine(v5,"Runs\tCast forward 1 trading day (to Wed 00:00)"));
       g_zact.zones[lz].ends=3;g_dirty=true;Render();ZoneX(FPNYToServer(NY(2026,11,20,17,0),1,2),ex);CHECK(g_zvis[v].xl==ex);
       ZoneTip(o,6,lines,accent);std::vector<string> v6(lines.v.begin(),lines.v.end());CHECK(PPHasLine(v6,"Runs\tTo the end of the week"));
       // An end the chart can't place yet (past its last candle): the right edge.
       g_xy_tmax=g_test_now;g_zact.zones[lz].ends=4;g_zact.zones[lz].cast=5;g_dirty=true;Render();
       {int w=VisOf(lz,t16);CHECK(w>=0 && g_zvis[w].xh==g_width-1 && g_zvis[w].xm==g_width-1 && ZoneEndX(g_test_now+86400)==g_width-1);}
       g_xy_tmax=0;
       g_zact.zones[lz].ends=0;g_dirty=true;Render();
       CHECK(g_zvis[v].xh==x1 && (!FindZoneAt(x1+50,yh,occ,kind) || kind!=5));                                       // within the zone only
       // The opening line: to the end of the week, or cast forward.
       g_zact.zones[lz].open_line=3;g_dirty=true;Render();ZoneX(FPNYToServer(NY(2026,11,20,17,0),1,2),ex);CHECK(g_zvis[v].xe==ex);
       g_zact.zones[lz].open_line=4;g_zact.zones[lz].cast=2;g_dirty=true;Render();ZoneX(FPNYToServer(NY(2026,11,18,17,0),1,2),ex);CHECK(g_zvis[v].xe==ex);
       ZoneTip(o,4,lines,accent);std::vector<string> v4(lines.v.begin(),lines.v.end());
       CHECK(PPHasLine(v4,"Runs\tCast forward 2 trading days (to Thu 00:00)"));
       // Lines that reach into the view keep their zone drawn when it formed before it.
       g_zact.zones[lz].open_line=0;g_zact.zones[lz].ends=4;g_zact.zones[lz].cast=1;
       g_cull_ok=true;g_vt0=(datetime)FPNYToServer(NY(2026,11,17,6,0),1,2);g_vt1=g_vt0+8*3600;g_dirty=true;Render();
       CHECK(VisOf(lz,t16)>=0);
       g_zact.zones[lz].ends=0;g_dirty=true;Render();CHECK(VisOf(lz,t16)<0);
       g_zact.zones[lz].open_line=4;g_dirty=true;Render();CHECK(VisOf(lz,t16)>=0);                                   // its opening line reaches in
       g_zact.zones[lz].open_line=0;
       g_cull_ok=false;
      }
    // ---- until taken: the 50% line once price has left it and comes back
    g_zact.zones[lz].ends=1;g_zact.zones[lz].midline=true;
    {double hi=g_zocc[i].hi,lo=g_zocc[i].lo,m=(hi+lo)/2;datetime te=g_zocc[i].te;
     for(auto& b:g_bars)
       {
        if(b.time<te || b.time>te+600)continue;
        long k=(b.time-te)/60;double c=k==3?m+0.0003*(hi-lo>0?1:1):m;                                                // on, on, on, away, then back on
        b.open=c;b.close=c;b.high=c+0.00001;b.low=c-0.00001;
        if(k==3){b.low=m+0.00002;b.high=m+0.00004;}
       }
     g_zocc[i].scan_to=0;g_zocc[i].mid_taken=0;g_zocc[i].mid_away=false;g_zocc[i].hi_taken=0;g_zocc[i].lo_taken=0;
     ZoneExtend(i,g_test_now);
     CHECK(g_zocc[i].mid_taken==te+4*60);
     {g_dirty=true;Render();int vv=VisOf(lz,t16),xt=0;ZoneX(g_zocc[i].mid_taken,xt);CHECK(vv>=0 && g_zvis[vv].xm==xt);}   // drawn to its take
     // The high and low taken already: the 50% line is still looked for.
     g_zocc[i].scan_to=0;g_zocc[i].mid_taken=0;g_zocc[i].mid_away=false;g_zocc[i].hi_taken=te;g_zocc[i].lo_taken=te;
     ZoneExtend(i,g_test_now);CHECK(g_zocc[i].mid_taken==te+4*60);
     g_zact.zones[lz].midline=false;g_zocc[i].scan_to=0;g_zocc[i].mid_taken=0;g_zocc[i].mid_away=false;g_zocc[i].hi_taken=0;g_zocc[i].lo_taken=0;
     ZoneExtend(i,g_test_now);CHECK(g_zocc[i].mid_taken==0);}                                                       // no 50% line: not tracked
    // Rebuilt occurrences start their 50% line over.
    {for(int k=0;k<g_zocc_n;k++){g_zocc[k].mid_taken=99;g_zocc[k].mid_away=true;}
     ZonesBuild();bool clean=g_zocc_n>0;for(int k=0;k<g_zocc_n;k++)if(g_zocc[k].mid_taken!=0 || g_zocc[k].mid_away)clean=false;CHECK(clean);}
    g_zact.enabled=false;g_zcfg.enabled=false;
   }

   // ==== 1.71.01: hover -- a line first, then the candle under the pointer, then the inside of a zone;
   // lines drawn exactly on top of each other are listed together
   {
    g_owner=true;g_hidden=false;g_popup=0;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_view_scale=2;g_tf=4;g_toolbar_x=10;g_toolbar_y=10;g_drag=0;g_prev_down=false;
    g_xy_t0=SV(2026,11,17,0,0);
    auto P=[&](int y){return 1.2-y/3000.0;};
    // An ORG zone over x 100..400 and y 200..300, its CE line at y 250 (synthetic screen data).
    FPPointConfig pc;FPPDefaults(pc);int org=FindRow(pc,"ORG");g_pact=pc;g_pact.enabled=true;g_pact.hover=true;
    g_pocc_n=1;ArrayResize(g_pocc,1);g_pocc[0].row=org;g_pocc[0].uid=pc.rows[org].uid;g_pocc[0].state=1;
    g_pocc[0].hi=P(200);g_pocc[0].lo=P(300);g_pocc[0].op=P(200);g_pocc[0].cl=P(300);g_pocc[0].dir=1;
    g_pocc[0].ts=g_xy_t0+100*60;g_pocc[0].te=g_pocc[0].ts;g_pocc[0].formed=g_pocc[0].ts;
    g_ppbox_n=1;ArrayResize(g_ppbox,1);g_ppbox[0].occ=0;g_ppbox[0].x0=100;g_ppbox[0].x1=400;g_ppbox[0].y0=200;g_ppbox[0].y1=300;g_ppbox[0].zone=true;
    g_ppline_n=1;ArrayResize(g_ppline,1);g_ppline[0].occ=0;g_ppline[0].part=2;g_ppline[0].x0=100;g_ppline[0].x1=400;g_ppline[0].y=250;
    // Candles at x 140, 200 and 260, from y 220 to 280: inside the zone, clear of its CE line.
    g_chart.clear();
    for(int x: {260,200,140}){MqlRates r{};r.time=g_xy_t0+60L*x;r.open=P(230);r.close=P(270);r.high=P(220);r.low=P(280);g_chart.push_back(r);}
    g_zact.enabled=false;g_zact.day_info=false;g_mouse_in=true;   // (1.72.04's day info over open chart space: off here)
    auto Hover=[&](int x,int y){g_mouse_x=x;g_mouse_y=y;UpdateHover();return g_tip_visible?g_tip_key:string("");};
    string cand=_Symbol+"  ";
    string t=Hover(200,270);CHECK(t.find(cand)!=string::npos && t.find("Open\t")!=string::npos && t.find("In\tORG")!=string::npos);  // the candle, in the ORG
    t=Hover(230,270);CHECK(t.find(cand)==string::npos && t.find("ORG")!=string::npos);                                    // between candles: the zone
    t=Hover(200,251);CHECK(t.find("ORG CE")!=string::npos && t.find(cand)==string::npos);                                 // on its CE line: the line
    t=Hover(200,320);CHECK(t=="");                                                                                     // outside everything
    g_pact.hover=false;t=Hover(200,270);CHECK(t.find(cand)!=string::npos && t.find("In\t")==string::npos);g_pact.hover=true;
    // A Fib level exactly on the CE line: both, the Fib first; one pixel apart: only the nearest.
    g_count=1;MakeFib(g_sets[0],901,"Hover fib",false,PERIOD_M5);
    g_geo[0].valid=true;g_geo[0].l=0;g_geo[0].r=999;g_geo[0].count=g_sets[0].count;g_geo[0].line=-1;
    for(int k=0;k<g_geo[0].count;k++){g_geo[0].ly[k]=FP_OFF;g_geo[0].ll[k]=0;g_geo[0].lr[k]=999;}
    g_geo[0].ly[0]=250;
    {MQLArr<string> fl;color c=clrNONE;FibTip(g_sets[0],0,fl,c);
     t=Hover(200,250);CHECK(t.find(fl[0])!=string::npos && t.find("\n\nORG CE")!=string::npos && t.find(fl[0])<t.find("ORG CE"));}
    g_geo[0].ly[0]=251;t=Hover(200,250);CHECK(t.find("ORG CE")==string::npos);
    // A Zones-window range high on the same pixel joins them.
    g_geo[0].ly[0]=250;
    FPZoneConfig zc;FPZoneDefaults(zc,false);g_zact=zc;g_zact.enabled=true;g_zact.hover=true;
    int ak=FindZone(g_zact,"Asian KZ");g_zact.zones[ak].box=true;
    g_zocc_n=1;ArrayResize(g_zocc,1);g_zocc[0].zone=ak;g_zocc[0].state=1;g_zocc[0].hi=P(250);g_zocc[0].lo=P(290);g_zocc[0].op=P(260);
    g_zocc[0].ts=g_xy_t0+100*60;g_zocc[0].te=g_zocc[0].ts+300*60;g_zocc[0].ny=(datetime)NY(2026,11,16,20,0);g_zocc[0].day=(int)FPDaysFromCivil(2026,11,17);
    g_zvis_n=1;ArrayResize(g_zvis,1);g_zvis[0].occ=0;g_zvis[0].x0=100;g_zvis[0].x1=400;g_zvis[0].yh=250;g_zvis[0].yl=290;g_zvis[0].yo=FP_OFF;
    g_zvis[0].xh=400;g_zvis[0].xl=400;g_zvis[0].xm=400;g_zvis[0].xe=401;g_zmark_n=0;
    t=Hover(200,250);CHECK(t.find("ORG CE")!=string::npos && t.find("Range high")!=string::npos);
    g_zvis[0].yh=251;t=Hover(200,250);CHECK(t.find("ORG CE")!=string::npos && t.find("Range high")==string::npos);g_zvis[0].yh=250;  // a pixel off: not
    // ... and with the Fib gone, the zone line leads and the price point follows.
    g_count=0;t=Hover(200,250);CHECK(t.find("ORG CE")!=string::npos && t.find("Range high")!=string::npos);
    // Each line once: the hovered one isn't listed again among those on top of it.
    auto Count=[&](const string& a,const string& w){int n=0;size_t q=0;while((q=a.find(w,q))!=string::npos){n++;q+=w.size();}return n;};
    CHECK(Count(t,"ORG CE")==1 && Count(t,"Range high")==1);
    // Two zone lines on one pixel, no price point there: both, each once; one hidden on this chart: only the other.
    g_ppline_n=0;g_ppbox_n=0;
    {int lk=FindZone(g_zact,"London KZ");g_zact.zones[lk].box=true;g_zact.zones[lk].midline=false;
     g_zocc_n=2;ArrayResize(g_zocc,2);g_zocc[1]=g_zocc[0];g_zocc[1].zone=lk;
     for(int k=0;k<2;k++)for(int q=0;q<4;q++){g_zocc[k].lflags[q]=0;g_zocc[k].lend[q]=0;}
     g_zvis_n=2;ArrayResize(g_zvis,2);g_zvis[1]=g_zvis[0];g_zvis[1].occ=1;
     t=Hover(200,250);CHECK(Count(t,"Range high")==2 && Count(t,"Asian KZ")==1 && Count(t,"London KZ")==1);
     g_zocc[1].lflags[0]=4;t=Hover(200,250);CHECK(Count(t,"Range high")==1 && Count(t,"London KZ")==0);g_zocc[1].lflags[0]=0;
     // An extended 50% line (past its zone) with another zone's high on it: both.
     g_zact.zones[ak].midline=true;g_zact.zones[ak].ends=2;g_zocc[0].live=false;g_zvis[0].xm=600;               // its 50%: y 270, x 400..600
     g_zvis[1].x0=420;g_zvis[1].x1=700;g_zvis[1].yh=270;g_zvis[1].yl=320;g_zvis[1].xh=700;g_zvis[1].xl=700;g_zvis[1].xm=700;
     {int oc=-1,kd=-1;CHECK(FindZoneAt(500,270,oc,kd) && oc==0 && kd==8);}
     t=Hover(500,270);CHECK(t.find("50% line, extended")!=string::npos && Count(t,"London KZ")==1 && Count(t,"Asian KZ")==1);}
    // Two Fib levels on one pixel: both, each once; a pixel apart: only the one under the pointer.
    g_zvis_n=0;g_zocc_n=0;
    g_count=2;MakeFib(g_sets[0],901,"Hover fib",false,PERIOD_M5);MakeFib(g_sets[1],902,"Second fib",false,PERIOD_M5);
    for(int q=0;q<2;q++)
      {g_geo[q].valid=true;g_geo[q].l=0;g_geo[q].r=999;g_geo[q].line=-1;g_geo[q].count=g_sets[q].count;
       for(int k=0;k<g_geo[q].count;k++){g_geo[q].ly[k]=FP_OFF;g_geo[q].ll[k]=0;g_geo[q].lr[k]=999;}}
    g_geo[0].ly[0]=250;g_geo[1].ly[0]=250;
    t=Hover(200,250);CHECK(Count(t,"Hover fib")==1 && Count(t,"Second fib")==1);
    g_geo[1].ly[0]=251;t=Hover(200,250);CHECK(Count(t,"Hover fib")==1 && Count(t,"Second fib")==0);
    g_count=0;
    g_zvis_n=0;g_zocc_n=0;g_zact.enabled=false;g_pocc_n=0;g_ppbox_n=0;g_ppline_n=0;g_chart.clear();g_mouse_in=false;HideTip();
   }

   // ==== 1.71.01: the risk tool -- numbers on their lines (short and long), crowded lines, the
   // shading switch and its file
   {
    g_owner=true;g_hidden=false;g_width=1000;g_height=600;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_popup=0;
    g_rgok=true;g_rgx0=100;g_rview.side=-1;g_rview.ntp=1;g_rview.tp_r[0]=2;g_rview.tp[0]=1.09;g_rdrag=0;g_risk.market=false;
    int th=14;
    auto Find=[&](const string& p){for(int i=0;i<g_rtag_n;i++)if(g_rtags[i].text.rfind(p,0)==0)return i;return -1;};
    // A short: the stop above the entry; stop and entry read above their lines, the target below.
    g_rgye=300;g_rgys=280;g_rgty[0]=340;RiskDraw();
    {int e=Find("S"),st=Find("SL "),tp=Find("TP1 ");
     if(e==st)e=-1;for(int i=0;i<g_rtag_n;i++)if(g_rtags[i].y==300)e=i;
     CHECK(st>=0 && tp>=0 && e>=0 && g_rtags[st].pos+th<=280 && g_rtags[e].pos+th<=300 && g_rtags[tp].pos>340);}
    // Lines closer than a text's height: the texts don't cover each other.
    g_rview.side=1;g_rgye=300;g_rgys=305;g_rgty[0]=290;RiskDraw();
    {int e=-1,st=-1;for(int i=0;i<g_rtag_n;i++){if(g_rtags[i].y==300)e=i;if(g_rtags[i].y==305)st=i;}
     CHECK(e>=0 && st>=0 && g_rtags[e].pos>300 && g_rtags[st].pos>305 && std::abs(g_rtags[e].pos-g_rtags[st].pos)>=th);}
    // The shading switch: off, no layers; on, the loss and profit areas.
    {MQLArr<FPLayer> layers;layers.v.resize(4);g_rgfar=340;
     g_rcfg.shade=false;CHECK(RiskShade(layers,0)==0);g_rcfg.shade=true;CHECK(RiskShade(layers,0)==2);g_rcfg.shade=false;
     ulong a=RiskFillSig(7);g_rcfg.shade=true;CHECK(RiskFillSig(7)!=a);g_rcfg.shade=false;}
    g_rgok=false;g_rtag_n=0;
    // The file: schema 2 keeps the switch; a 1.71 file (schema 1) reads as lines only.
    {FPRiskConfig c;FPRDefaults(c);CHECK(!c.shade);c.shade=true;CHECK(FPRWriteFile("s2.risk",c));
     FPRiskConfig r;FPRDefaults(r);CHECK(FPRReadFile("s2.risk",r) && r.shade);
     int f=FileOpen("s1.risk",FILE_WRITE|FILE_BIN,'\t',0);
     FileWriteInteger(f,FPR_MAGIC,4);FileWriteInteger(f,1,4);FileWriteInteger(f,1,4);FileWriteDouble(f,100);FileWriteDouble(f,0.5);FileWriteDouble(f,10000);
     FileWriteInteger(f,0,4);WText(f,"2");WText(f,"3");FileWriteInteger(f,0,4);FileWriteInteger(f,FPR_END,4);FileClose(f);
     FPRiskConfig o;FPRDefaults(o);o.shade=true;CHECK(FPRReadFile("s1.risk",o) && !o.shade && o.percent==0.5);
     // A switch that is neither 0 nor 1 is refused. It follows the targets: 4+4+4+8+8+8+4+(4+1)+(4+1) = 50 bytes in.
     string s3=g_disk["s2.risk"];CHECK(s3.size()>54 && s3[50]==1 && s3[51]==0);
     s3[50]=2;g_disk["s3.risk"]=s3;{FPRiskConfig q;FPRDefaults(q);CHECK(!FPRReadFile("s3.risk",q));}
     string s4=g_disk["s2.risk"];s4[4]=(char)(FPR_SCHEMA+1);g_disk["s4.risk"]=s4;{FPRiskConfig q;FPRDefaults(q);CHECK(!FPRReadFile("s4.risk",q));}}  // a newer version's
    // The Risk window's switch.
    g_rstore="mem.risk";FPRDefaults(g_rcfg);OpenRisk();CHECK(g_reditor && !g_redit.shade);
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("W.Shade"))>=0);
    Click(UIS("W.Shade"));CHECK(g_redit.shade);
    {MQLArr<FPLayer> layers;layers.v.resize(4);g_rgok=true;g_rview.side=1;g_rgx0=100;g_rgye=300;g_rgys=320;g_rview.ntp=1;g_rgty[0]=280;g_rgfar=340;
     CHECK(!g_rcfg.shade && RiskShade(layers,0)==2);g_rgok=false;}                                                  // shown while the window is open
    Click(UIS("W.OK"));CHECK(!g_reditor && g_rcfg.shade);
    {FPRiskConfig r;FPRDefaults(r);CHECK(FPRReadFile("mem.risk",r) && r.shade);}
    FPRDefaults(g_rcfg);
   }

   // ==== 1.71.01: zone lines and Fib levels -- ray back or forward, hide, row, drag the end
   {
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_view_scale=2;g_view_max=1.2;g_cull_ok=false;g_drag=0;g_prev_down=false;g_first_bar=0;g_chart.clear();
    g_pact.enabled=false;g_psel_uid=0;
    long t16=FPDaysFromCivil(2026,11,16),t17=t16+1;
    g_store="mem171.bin";g_zlflag_store="mem171.bin.zln";g_flflag_store="mem171.bin.lvl";
    g_disk.erase(g_zlflag_store);g_disk.erase(g_flflag_store);g_zlflag_n=0;g_flflag_n=0;
    FPZoneConfig zc;FPZoneDefaults(zc,false);int lz=FindZone(zc,"London KZ");
    for(int q=0;q<zc.count;q++)zc.zones[q].enabled=q==lz;                                                         // its lines alone on the chart
    zc.zones[lz].box=true;zc.zones[lz].midline=true;zc.zones[lz].ends=0;zc.zones[lz].open_line=0;
    g_zcfg=zc;g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=3;ZoneResolveBroker();
    g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);
    MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
    g_xy_t0=FPNYToServer(NY(2026,11,16,2,0),1,2)-200*60;                                                             // Monday's London KZ: x 200..380
    g_zocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
    auto VisOf=[&](int zone,long day){for(int q=0;q<g_zvis_n;q++){int o=g_zvis[q].occ;if(g_zocc[o].zone==zone && g_zocc[o].day==(int)day)return q;}return -1;};
    int v=VisOf(lz,t16);CHECK(v>=0);
    if(v>=0)
      {
       int o=g_zvis[v].occ,x0=g_zvis[v].x0,x1=g_zvis[v].x1,yh=g_zvis[v].yh,yl=g_zvis[v].yl,occ=-1,kind=-1;
       uint uid=g_zact.zones[lz].uid;
       CHECK(x0==198 && x1==378 && g_zvis[v].xh==x1);                                                                // half a bar to the left
       // Select the high (the top of its box) with a click; its buttons appear.
       BeginMouse(x0+50,yh);EndMouse(x0+50,yh);
       CHECK(ZLSelValid() && g_zsel_part==0 && g_zsel==o && g_psel_uid==0);
       // Another day's occurrence of the zone isn't the selected line.
       {int o17=-1;for(int q=0;q<g_zocc_n;q++)if(g_zocc[q].zone==lz && g_zocc[q].day==(int)t17)o17=q;
        CHECK(o17>=0);g_zsel=o17;CHECK(!ZLSelValid());g_zsel=o;CHECK(ZLSelValid());}
       // Selecting a price point drops it; so does Esc. A press on the zone's edge (not a line) selects nothing.
       {g_pact.enabled=true;g_pocc_n=1;ArrayResize(g_pocc,1);g_pocc[0].uid=5;g_pocc[0].key=1;g_pocc[0].row=0;
        g_ppline_n=1;ArrayResize(g_ppline,1);g_ppline[0].occ=0;g_ppline[0].part=0;g_ppline[0].x0=0;g_ppline[0].x1=999;g_ppline[0].y=20;
        CHECK(PPPress(500,20) && g_zsel_uid==0 && !ZLSelValid() && g_psel_uid==5);
        PPClearSel();g_pact.enabled=false;g_pocc_n=0;g_ppline_n=0;}
       g_fake_ticks+=1000;BeginMouse(x0+50,yh);EndMouse(x0+50,yh);CHECK(ZLSelValid());
       {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}CHECK(!ZLSelValid() && g_zsel_uid==0);
       {bool lf=g_zact.lines_full;g_zact.lines_full=true;                                                             // its edges drawn full height
        CHECK(FindZoneAt(x0,100,occ,kind) && kind==7 && !ZLPress(x0,100) && g_zsel_uid==0);g_zact.lines_full=lf;}
       g_fake_ticks+=1000;BeginMouse(x0+50,yh);EndMouse(x0+50,yh);CHECK(ZLSelValid() && g_zsel_part==0);
       g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.RayF"))>=0 && g_texts[UIS("X.Row")]=="Row..." && RegFind(UIS("X.Reset"))<0);
       CHECK(HitPointChip(g_pchip_x+U(5),g_pchip_y+U(5)));                                                          // a press on its buttons isn't a chart press
       // Ray it forward: it runs on past the zone to the right edge (this chart only).
       Click(UIS("X.RayF"));g_dirty=true;Render();
       CHECK((g_zocc[o].lflags[0]&8)!=0 && g_zvis[v].xh==g_width-1 && g_zvis[v].xl==x1);
       CHECK(FindZoneAt(x1+100,yh,occ,kind) && occ==o && kind==5);
       {MQLArr<string> ln;color c=clrNONE;ZoneTip(o,5,ln,c);std::vector<string> vl(ln.v.begin(),ln.v.end());
        CHECK(PPHasLine(vl,"Rayed forward to the right edge") && PPHasLine(vl,"Selected: ray it, hide it, or drag its right end"));}
       // ... and back: from the chart's first candle (none known here: as far as it goes).
       Click(UIS("X.RayB"));g_dirty=true;Render();
       CHECK((g_zocc[o].lflags[0]&1)!=0 && FindZoneAt(100,yh,occ,kind) && occ==o && kind==1);
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       {bool left=false;for(auto& q:g_rects)if(!q.fill && q.y0<=yh && yh<=q.y1 && q.x1<x0-5)left=true;CHECK(left);}        // drawn from the left
       {MQLArr<string> ln;color c=clrNONE;ZoneTip(o,1,ln,c);std::vector<string> vl(ln.v.begin(),ln.v.end());CHECK(PPHasLine(vl,"Rayed back to the chart's first candle"));}
       CHECK(!FindZoneAt(100,yl,occ,kind) || occ!=o);                                                                 // the low: not rayed
       {ZLLoadFlags();CHECK(g_zlflag_n==1 && g_zlflags[0].uid==uid && g_zlflags[0].key==t16 && g_zlflags[0].part==0 && g_zlflags[0].flags==9);}
       // Rays survive a rebuild of the zones (stored by the zone's identity and day).
       g_zocc_dirty=true;for(int f=0;f<5;f++){g_dirty=true;Render();}v=VisOf(lz,t16);o=g_zvis[v].occ;
       CHECK(g_zvis[v].xh==g_width-1 && (g_zocc[o].lflags[0]&9)==9 && ZLSelValid() && g_zsel==o);
       // ... and one that moves it in the list: the selection follows it.
       g_zact.days_back=5;g_zocc_dirty=true;for(int f=0;f<5;f++){g_dirty=true;Render();}
       CHECK(ZLSelValid() && g_zsel!=o && g_zocc[g_zsel].day==(int)t16 && (g_zocc[g_zsel].lflags[0]&9)==9);
       g_zact.days_back=3;g_zocc_dirty=true;for(int f=0;f<5;f++){g_dirty=true;Render();}v=VisOf(lz,t16);o=g_zvis[v].occ;CHECK(ZLSelValid() && g_zsel==o);
       // Culled no longer: rayed forward, it reaches a view that starts after it.
       g_cull_ok=true;g_vt0=(datetime)FPNYToServer(NY(2026,11,17,6,0),1,2);g_vt1=g_vt0+8*3600;g_dirty=true;Render();
       CHECK(VisOf(lz,t16)>=0);
       // ... and rayed back, one that ends before it.
       g_vt0=(datetime)FPNYToServer(NY(2026,11,13,6,0),1,2);g_vt1=g_vt0+8*3600;g_dirty=true;Render();CHECK(VisOf(lz,t16)>=0);
       ZLSetFlags(uid,t16,0,8,0);g_dirty=true;Render();CHECK(VisOf(lz,t16)<0);ZLSetFlags(uid,t16,0,9,0);
       g_cull_ok=false;g_dirty=true;Render();v=VisOf(lz,t16);
       // Ray forward off again, then hide it: gone from the chart and from clicks; shown again from the zone's options.
       Click(UIS("X.RayF"));Click(UIS("X.RayB"));CHECK(g_zocc[o].lflags[0]==0 && g_zlflag_n==0);
       BeginMouse(x0+50,yh);EndMouse(x0+50,yh);CHECK(ZLSelValid());
       ZLSetFlags(uid,t16,1,1,0);                                                                                      // the low rayed back: not hidden
       Click(UIS("X.Hide"));g_dirty=true;Render();
       CHECK(ZLHid(o,0) && !ZLSelValid() && ZLHiddenCount(uid)==1 && (!FindZoneAt(x0+50,yh,occ,kind) || kind!=1));
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       {bool drawn=false;for(auto& q:g_rects)if(!q.fill && q.y0<=yh && yh<=q.y1 && q.x0<=x0+50 && x0+50<=q.x1)drawn=true;CHECK(!drawn);}  // nor drawn
       ZLSetFlags(uid,t16,1,0,0);
       g_zcfg=g_zact;OpenZones();ZoneMorePopup(lz);g_ui_dirty=true;BuildUI();
       CHECK(g_texts[Obj("Q.HidL")]=="1 line hidden on this chart");
       ZonePopupClick(Obj("Q.ShowZ"));CHECK(ZLHiddenCount(uid)==0 && !ZLHid(o,0));
       ClosePopup();CloseZones();g_dirty=true;Render();v=VisOf(lz,t16);
       // Drag the low's right end: from the zone's end, to the right; Esc puts it back; Reset end undoes it.
       BeginMouse(x0+50,yl);EndMouse(x0+50,yl);CHECK(ZLSelValid() && g_zsel_part==1);
       {int ex=0,ey=0;CHECK(ZLSelEnd(ex,ey) && ex==x1 && ey==yl);}
       BeginMouse(x1-60,yl);CHECK(!g_ppdrag);EndMouse(x1-60,yl);CHECK(ZLSelValid() && g_zsel_part==1);               // on the line, away from its end: no drag
       BeginMouse(x1,yl);CHECK(g_ppdrag && g_ppdrag_kind==1);MoveMouse(x1+100,yl);CHECK(g_zocc[o].lend[1]==g_xy_t0+60L*(x1+100));
       {long lp=27;double dp=0;string sp="";OnChartEvent(CHARTEVENT_KEYDOWN,lp,dp,sp);}
       CHECK(!g_ppdrag && g_zocc[o].lend[1]==0);
       BeginMouse(x1,yl);MoveMouse(x1+100,yl);EndMouse(x1+120,yl);
       CHECK(!g_ppdrag && g_ppdrag_kind==0 && g_zocc[o].lend[1]==g_xy_t0+60L*(x1+120) && g_zlflag_n==1 && g_zlflags[0].part==1);
       g_dirty=true;Render();
       CHECK(g_zvis[v].xl==x1+118 && FindZoneAt(x1+60,yl,occ,kind) && occ==o && kind==6 && (!FindZoneAt(x1+150,yl,occ,kind) || kind!=6));
       {int ex=0,ey=0;CHECK(ZLSelEnd(ex,ey) && ex==x1+118 && ey==yl);}                                               // the grip follows it
       g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.Reset"))>=0);
       Click(UIS("X.Reset"));g_dirty=true;Render();CHECK(g_zocc[o].lend[1]==0 && g_zvis[v].xl==x1 && g_zlflag_n==0);
       // A ray forward replaces an end dragged by hand.
       BeginMouse(x1,yl);MoveMouse(x1+100,yl);EndMouse(x1+100,yl);CHECK(g_zocc[o].lend[1]>0);
       g_ui_dirty=true;BuildUI();Click(UIS("X.RayF"));CHECK(g_zocc[o].lend[1]==0 && (g_zocc[o].lflags[1]&8)!=0);
       // ... and a dragged end replaces a ray forward (its grip at the right edge).
       g_dirty=true;Render();
       {int ex=0,ey=0;CHECK(ZLSelEnd(ex,ey) && ex==g_width-1);BeginMouse(ex,yl);MoveMouse(x1+80,yl);EndMouse(x1+80,yl);}
       CHECK((g_zocc[o].lflags[1]&8)==0 && g_zocc[o].lend[1]==g_xy_t0+60L*(x1+80));
       g_ui_dirty=true;BuildUI();Click(UIS("X.Reset"));CHECK(g_zocc[o].lflags[1]==0 && g_zocc[o].lend[1]==0 && g_zlflag_n==0);
       // Not before the zone's start.
       BeginMouse(x0+50,yl);EndMouse(x0+50,yl);BeginMouse(x1,yl);MoveMouse(10,yl);CHECK(g_zocc[o].lend[1]==g_zocc[o].ts+60);PPDragCancel();
       // Row... opens the zone in the Zones window.
       BeginMouse(x0+50,yh);EndMouse(x0+50,yh);g_ui_dirty=true;BuildUI();
       Click(UIS("X.Row"));CHECK(g_zeditor && !ZLSelValid());CloseZones();
       {int last=g_zcfg.count-1;OpenZonesAt(last);CHECK(g_zeditor && g_ztab==3 && g_zpage>0 && g_zpage==last/(int)MathMax(1,g_rows-1));CloseZones();}  // at its page
       // The opening line rayed back: from the chart's first candle to the zone.
       g_zact.zones[lz].open_line=1;g_dirty=true;Render();v=VisOf(lz,t16);
       {int yo=g_zvis[v].yo;CHECK(yo!=FP_OFF);
        ZLSetFlags(uid,t16,3,1,0);g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;CHECK(RowPieces(yo,0,x0-20)>0);
        ZLSetFlags(uid,t16,3,0,0);g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;CHECK(RowPieces(yo,0,x0-20)==0);}
       g_zact.zones[lz].open_line=0;g_dirty=true;Render();v=VisOf(lz,t16);
       // A damaged file loads nothing.
       ZLSetFlags(uid,t16,2,1,0);string good=g_disk[g_zlflag_store];
       g_disk[g_zlflag_store]=good.substr(0,good.size()-1);ZLLoadFlags();CHECK(g_zlflag_n==0);
       g_disk[g_zlflag_store]=good+"xxxx";ZLLoadFlags();CHECK(g_zlflag_n==0);                                       // bytes after its end
       {string bad=good;CHECK(bad.size()>24 && bad[20]==2);bad[20]=5;g_disk[g_zlflag_store]=bad;ZLLoadFlags();CHECK(g_zlflag_n==0);}  // no such line
       g_disk[g_zlflag_store]=good;ZLLoadFlags();CHECK(g_zlflag_n==1);
       g_owner=false;CHECK(!ZLSaveFlags() && !FLSaveFlags());g_owner=true;                                          // another copy saves nothing
       ZLSetFlags(uid,t16,2,0,0);
      }
    g_zact.enabled=false;g_zcfg.enabled=false;PPClearSel();
    // ---- Fib levels: select one with a click; ray it left or right by itself; hide it; edit
    g_xy_t0=0;g_count=1;MakeFib(g_sets[0],777,"Level fib",false,PERIOD_M5);
    g_sets[0].left=6000;g_sets[0].ta=6000;g_sets[0].right=30000;g_sets[0].tb=30000;                                  // x 100 .. 500
    g_dirty=true;Render();
    CHECK(g_geo[0].valid && g_geo[0].xl==100 && g_geo[0].xr==500);
    int k=1,ky=g_geo[0].ly[1];
    g_fake_ticks+=1000;BeginMouse(200,ky);EndMouse(200,ky);
    CHECK(g_selected==0 && FLSelValid() && g_fsel_level==k);
    // Not while its properties are open, nor once the level is off; a press away from every level selects none.
    g_editor=true;CHECK(!FLSelValid());g_editor=false;
    g_sets[0].levels[k].enabled=false;CHECK(!FLSelValid());g_sets[0].levels[k].enabled=true;CHECK(FLSelValid());
    {int top=1<<30;for(int q=0;q<g_geo[0].count;q++)if(g_geo[0].ly[q]!=FP_OFF && g_geo[0].ly[q]<top)top=g_geo[0].ly[q];
     FLSelect(0,200,top-40);CHECK(g_fsel_level==-1 && g_fsel_uid==0 && !FLSelValid());}
    FLSelect(0,200,ky);CHECK(FLSelValid() && g_fsel_level==k);
    // The selected level reads a little bolder.
    g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    {int h=0,h0=0;for(auto& q:g_rects)if(!q.fill && q.x0<=200 && 200<=q.x1){if(q.y0<=ky && ky<=q.y1)h=std::max(h,q.y1-q.y0+1);
       if(q.y0<=g_geo[0].ly[0] && g_geo[0].ly[0]<=q.y1)h0=std::max(h0,q.y1-q.y0+1);}
     CHECK(h==g_sets[0].levels[k].width+1 && h0==g_sets[0].levels[0].width);}
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.RayF"))>=0 && g_texts[UIS("X.Row")]=="Edit...");
    Click(UIS("X.RayF"));g_dirty=true;Render();
    CHECK(g_geo[0].lr[k]==g_width-1 && g_geo[0].lr[0]==500 && g_geo[0].ll[k]==100 && FibRayR(0,k) && !FibRayR(0,0));
    // Drawn to the edge (the others to their anchor), its label with it when labels sit right and float.
    g_sets[0].label_h=1;g_sets[0].label_float=true;
    g_rects.clear();g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
    {bool far=false,far0=false;for(auto& q:g_rects)if(!q.fill && q.x1>=850){if(q.y0<=ky && ky<=q.y1)far=true;if(q.y0<=g_geo[0].ly[0] && g_geo[0].ly[0]<=q.y1)far0=true;}
     CHECK(far && !far0);}
    {int lx=-1,lx0=-1;for(auto& q:g_texts_out){if(std::abs(q.y-ky)<=16)lx=std::max(lx,q.x);if(std::abs(q.y-g_geo[0].ly[0])<=16)lx0=std::max(lx0,q.x);}
     CHECK(lx>700 && lx0>=0 && lx0<500);}
    g_sets[0].label_h=0;g_sets[0].label_float=false;
    {int slot=-1,lv=-1;CHECK(FindFibAt(800,ky,slot,lv) && slot==0 && lv==k);CHECK(!FindFibAt(800,g_geo[0].ly[0],slot,lv));}
    CHECK(HitSetup(g_sets[0],0,800,ky) && !HitSetup(g_sets[0],0,800,g_geo[0].ly[0]));
    Click(UIS("X.RayB"));g_dirty=true;Render();CHECK(g_geo[0].ll[k]==0 && FLFlags(0,k)==9);
    Click(UIS("X.RayF"));Click(UIS("X.RayB"));CHECK(g_flflag_n==0);                                                // both undone: nothing stored
    // A drawing rayed left: one level un-rayed by itself, then rayed again.
    g_sets[0].ray_left=true;g_dirty=true;Render();CHECK(g_geo[0].ll[k]==0);
    Click(UIS("X.RayB"));g_dirty=true;Render();CHECK(g_geo[0].ll[k]==100 && FLFlags(0,k)==2 && !FibRayL(0,k));
    Click(UIS("X.RayB"));g_dirty=true;Render();CHECK(g_geo[0].ll[k]==0 && FLFlags(0,k)==0 && FibRayL(0,k));
    g_sets[0].ray_left=false;g_dirty=true;Render();
    // A drawing rayed right: one level un-rayed by itself.
    g_sets[0].ray_right=true;g_dirty=true;Render();CHECK(g_geo[0].lr[k]==g_width-1);
    Click(UIS("X.RayF"));g_dirty=true;Render();CHECK(g_geo[0].lr[k]==500 && g_geo[0].lr[0]==g_width-1 && FLFlags(0,k)==16);
    // Stored with the chart, by the drawing and the level's value.
    FLLoadFlags();CHECK(g_flflag_n==1 && g_flflags[0].uid==777 && g_flflags[0].value==g_sets[0].levels[k].value && g_flflags[0].flags==16);
    {string good=g_disk[g_flflag_store];g_disk[g_flflag_store]=good+"x";FLLoadFlags();CHECK(g_flflag_n==0);g_disk[g_flflag_store]=good;FLLoadFlags();}
    // Culling: a drawing before the view with a level rayed right still draws that level.
    g_sets[0].ray_right=false;Click(UIS("X.RayF"));CHECK(FLFlags(0,k)==8);
    g_cull_ok=true;g_vt0=60000;g_vt1=90000;g_dirty=true;Render();CHECK(g_geo[0].valid);
    FLSetFlags(777,g_sets[0].levels[k].value,0);g_dirty=true;Render();CHECK(!g_geo[0].valid);g_cull_ok=false;g_dirty=true;Render();
    // Hide: the level is switched off in the drawing; Edit... opens its properties at the levels.
    g_fake_ticks+=1000;BeginMouse(200,ky);EndMouse(200,ky);CHECK(FLSelValid());g_ui_dirty=true;BuildUI();
    Click(UIS("X.Hide"));CHECK(!g_sets[0].levels[k].enabled && !FLSelValid());
    g_sets[0].levels[k].enabled=true;g_dirty=true;Render();
    g_fake_ticks+=1000;BeginMouse(200,ky);EndMouse(200,ky);g_ui_dirty=true;BuildUI();
    Click(UIS("X.Row"));CHECK(g_editor && g_tab==2 && !FLSelValid());CloseEditor();
    g_count=0;g_selected=-1;g_flflag_n=0;PPClearSel();
    // Both stores are read with the chart's drawings.
    {FPZoneConfig kz=g_zcfg,ka=g_zact;FPPointConfig kp=g_pcfg,kq=g_pact;FPRiskConfig kr=g_rcfg;
     ZLSetFlags(5,t16,0,1,0);FLSetFlags(777,0.5,8);g_zlflag_n=0;g_flflag_n=0;
     LoadState();CHECK(g_zlflag_n==1 && g_flflag_n==1);
     ZLSetFlags(5,t16,0,0,0);FLSetFlags(777,0.5,0);g_count=0;g_selected=-1;
     g_zcfg=kz;g_zact=ka;g_pcfg=kp;g_pact=kq;g_rcfg=kr;}
   }

   // ==== 1.71.01: price points -- taken by any price, a level's own session, or the sessions chosen;
   // tabs of your own
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_first_bar=0;g_chart.clear();
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem171p.pts";g_disk.erase("mem171p.pts");g_pocc_n=0;PPClearSel();
    long dtue=FPDaysFromCivil(2026,11,17);
    FPPointConfig pc;FPPDefaults(pc);
    int lon=FindRow(pc,"London"),asia=FindRow(pc,"Asia"),nys=FindRow(pc,"New York");
    CHECK(pc.taken_by==0 && pc.ngroups==6 && pc.rows[lon].counts && FPP_SCHEMA>=4);
    g_pact=pc;
    // ---- windows: wrapping past midnight; a candle that overlaps a session
    CHECK(FPPInWindow(1200,1140,240) && FPPInWindow(100,1140,240) && !FPPInWindow(300,1140,240) && FPPInWindow(600,480,1020) && !FPPInWindow(1020,480,1020));
    CHECK(FPPOverlaps(1140,240,1110,60) && !FPPOverlaps(1140,240,1070,60) && FPPOverlaps(480,1020,1019,1) && !FPPOverlaps(480,1020,1020,60));
    CHECK(FPPOverlaps(570,585,540,60) && !FPPOverlaps(540,600,480,60));          // a window inside an hour; an hour that ends as it opens
    // ---- a level's own session: the row itself; else the session that opened last; else the next to open
    CHECK(FPPOwnSession(lon,600)==lon && FPPOwnSession(-1,585)==nys && FPPOwnSession(-1,210)==lon && FPPOwnSession(-1,1080)==asia && FPPOwnSession(-1,1200)==asia);
    // ---- which candles count
    {MQLArr<int> own;own.v.assign(FPP_PARTS,-1);own[0]=lon;own[1]=nys;
     g_pact.taken_by=0;CHECK(FPPCountMask(own,SV(2026,11,17,13,5),60)==-1);
     g_pact.taken_by=1;int m=FPPCountMask(own,SV(2026,11,17,13,5),60);CHECK((m&1)==0 && (m&2)!=0 && (m&4)!=0);   // 13:05: not London, New York
     m=FPPCountMask(own,SV(2026,11,17,11,0),60);CHECK((m&1)!=0 && (m&2)!=0);
     m=FPPCountMask(own,SV(2026,11,17,12,0),3600);CHECK((m&1)==0);m=FPPCountMask(own,SV(2026,11,17,11,30),3600);CHECK((m&1)!=0);   // an hour in London
     g_pact.taken_by=2;for(int r=0;r<g_pact.count;r++)g_pact.rows[r].counts=r==lon;
     CHECK(FPPCountMask(own,SV(2026,11,17,10,0),60)==-1 && FPPCountMask(own,SV(2026,11,17,13,0),60)==0);
     for(int r=0;r<g_pact.count;r++)g_pact.rows[r].counts=false;CHECK(FPPCountMask(own,SV(2026,11,17,13,0),60)==-1);}  // none chosen: all count
    {g_pact=pc;g_pact.taken_by=1;uint s1=FPPRuleSig();g_pact.taken_by=2;CHECK(FPPRuleSig()!=s1);g_pact=pc;}      // a new rule takes them over
    // ---- end to end: Tuesday's London high, taken at 13:05 by any price
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);
    g_pcfg=pc;g_pcfg.days_back=3;g_pact=g_pcfg;g_pocc_dirty=true;
    for(int f=0;f<40;f++){g_dirty=true;Render();}
    int l=OccOf(lon,dtue);CHECK(l>=0 && g_pocc[l].tk[0]==SV(2026,11,17,13,5));
    auto Rescan=[&](){g_pocc_dirty=true;g_dirty=true;Render();PPScanAll(g_test_now);l=OccOf(lon,dtue);};
    g_pact.taken_by=1;Rescan();CHECK(l>=0 && g_pocc[l].tk[0]==0);                                                 // its own session: London; 13:05 isn't
    g_pact.taken_by=2;for(int r=0;r<g_pact.count;r++)g_pact.rows[r].counts=r==nys;Rescan();
    CHECK(l>=0 && g_pocc[l].tk[0]==SV(2026,11,17,13,5));                                                           // only New York counts: taken
    for(int r=0;r<g_pact.count;r++)g_pact.rows[r].counts=r==asia;Rescan();CHECK(l>=0 && g_pocc[l].tk[0]==0);         // only Asia: not
    g_pact.taken_by=0;Rescan();CHECK(l>=0 && g_pocc[l].tk[0]==SV(2026,11,17,13,5));
    // The newest candles, read as they come: the same rule.
    g_pact.taken_by=1;Rescan();CHECK(l>=0 && g_pocc[l].tk[0]==0);
    g_test_now=SV(2026,11,17,14,2);PPMakeBars(g_test_now);PPSetBar(2026,11,17,14,1,1.1,1.1060,1.0999,1.1);
    {datetime st=g_pocc[l].scan_to;CHECK(st>=g_test_now-120 && st<=SV(2026,11,17,14,1));
     PPTail(g_test_now);CHECK(g_pocc[l].tk[0]==0);                                                                    // 14:01 is New York's
     g_pact.taken_by=0;g_pocc[l].scan_to=st;PPTail(g_test_now);CHECK(g_pocc[l].tk[0]==SV(2026,11,17,14,1));}        // any price: taken
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);
    // Older candles, read by the hour and then the minute: an hour partly in the session takes a level
    // only by its minutes inside it (New York from 09:30 here).
    {g_pcfg=pc;g_pcfg.days_back=10;g_pcfg.taken_by=1;g_pcfg.rows[nys].start=570;g_pact=g_pcfg;
     g_test_now=SV(2026,11,25,14,0);PPMakeBars(g_test_now);
     PPSetBar(2026,11,23,9,10,1.1,1.1060,1.0999,1.1);                                                                // Monday 09:10, before New York
     PPSetBar(2026,11,24,9,45,1.1,1.1062,1.0999,1.1);                                                                // Tuesday 09:45, in it
     g_pocc_dirty=true;for(int f=0;f<60;f++){g_dirty=true;Render();}PPScanAll(g_test_now);
     int ny=OccOf(nys,dtue);
     CHECK(ny>=0 && g_pocc[ny].state==1 && std::fabs(g_pocc[ny].hi-1.1051)<1e-9 && g_pocc[ny].tk[0]==SV(2026,11,24,9,45));
     g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_pcfg=pc;g_pcfg.days_back=3;g_pact=g_pcfg;g_pocc_dirty=true;}
    // ---- settings: schema 4 round trip; a 1.71 file (schema 3); limits
    {FPPointConfig c=pc;c.taken_by=2;c.rows[lon].counts=false;c.ngroups=8;c.gname[6]="My levels";c.gname[7]="Opens";c.group_on[7]=false;c.group_tf[6]=11;
     c.rows[asia].group=6;
     CHECK(FPPWriteFile("t4.points",c));
     FPPointConfig r;CHECK(FPPReadFile("t4.points",r) && r.taken_by==2 && !r.rows[lon].counts && r.rows[nys].counts && r.ngroups==8);
     CHECK(r.gname[6]=="My levels" && r.gname[7]=="Opens" && !r.group_on[7] && r.group_tf[6]==11 && r.rows[asia].group==6);
     FPPointConfig b=c;b.taken_by=3;CHECK(!FPPWriteFile("bad.points",b));
     b=c;b.ngroups=5;CHECK(!FPPWriteFile("bad.points",b));b=c;b.ngroups=11;CHECK(!FPPWriteFile("bad.points",b));
     b=c;b.ngroups=6;CHECK(!FPPWriteFile("bad.points",b));                                                           // a row in a tab that is gone
     WritePointsV1("v3.points",pc,0,3);
     FPPointConfig o;o.taken_by=2;CHECK(FPPReadFile("v3.points",o) && o.taken_by==0 && o.ngroups==6 && o.rows[lon].counts && o.rows[lon].sname=="LN");}
    // ---- the window: Taken by, sessions, tabs of your own
    g_pcfg=pc;g_pstore="mem171p.points";g_disk.erase("mem171p.points");OpenPoints();g_ptab=0;g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("N.TakenBy1"))>=0 && RegFind(UIS("N.Sess"+PPKey(lon)))>=0);
    PointsClick("TakenBy2");CHECK(g_pedit.taken_by==2);PointsClick("TakenBy1");CHECK(g_pedit.taken_by==1);
    PointsClick("Sess"+PPKey(lon));CHECK(g_pedit.taken_by==2 && g_pedit.rows[lon].counts);                         // first: only switches to Only
    PointsClick("Sess"+PPKey(lon));CHECK(!g_pedit.rows[lon].counts);PointsClick("Sess"+PPKey(lon));CHECK(g_pedit.rows[lon].counts);
    g_ptab=3;g_pfilter=-1;g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.AddTab"))>=0 && RegFind(UIS("N.TabName6"))<0);
    PointsClick("AddTab");CHECK(g_pedit.ngroups==7 && g_pfilter==6 && g_pedit.gname[6]=="Tab 1" && g_pedit.group_on[6] && g_pedit.group_tf[6]==20);
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.Flt7"))>=0 && RegFind(UIS("N.TabName6"))>=0);
    PointsClick("Flt0");CHECK(g_pfilter==-1);PointsClick("Flt7");CHECK(g_pfilter==6);g_ui_dirty=true;BuildUI();
    {string keep=g_pedit.gname[6];g_pedit.gname[6]="";CHECK(FPPGroupName(6)=="Tab 1");g_pedit.gname[6]=keep;}     // unnamed: by its place
    g_ui_dirty=false;PEndEdit(UIS("N.TabName6"));CHECK(g_pedit.gname[6]=="Tab 1" && !g_ui_dirty);                    // unchanged: no rebuild
    ObjectSetString(0,UIS("N.TabName6"),OBJPROP_TEXT," My levels ");PEndEdit(UIS("N.TabName6"));CHECK(g_pedit.gname[6]=="My levels" && FPPGroupName(6)=="My levels" && g_ui_dirty);
    {int n=g_pedit.count;PointsClick("Add");CHECK(g_pedit.count==n+1 && g_pedit.rows[n].group==6 && g_pfilter==6);
     PointsClick("DelTab");CHECK(g_pedit.ngroups==7 && g_status.find("Move its rows")==0);                         // not while it has rows
     // Its options list your tabs too; the row moves back to Sessions.
     g_ui_dirty=true;BuildUI();PointsClick("More"+PPKey(n));CHECK(g_popup==16 && RegFind(Obj("Q.G6"))>=0);
     PPPopupClick(Obj("Q.G4"));CHECK(g_pedit.rows[n].group==4);PPPopupClick(Obj("Q.G6"));CHECK(g_pedit.rows[n].group==6);
     PPPopupClick(Obj("Q.G4"));CHECK(g_pedit.rows[n].group==4);ClosePopup();
     int h7=PointMoreHeight(g_pedit.rows[n]);
     g_pfilter=6;PointsClick("DelTab");CHECK(g_pedit.ngroups==6 && g_pfilter==-1 && PointMoreHeight(g_pedit.rows[n])==h7-26);}
    for(int k=0;k<4;k++)PointsClick("AddTab");                                                                    // fast clicks: names stay their own
    CHECK(g_pedit.gname[6]=="Tab 1" && g_pedit.gname[7]=="Tab 2" && g_pedit.gname[9]=="Tab 4");
    // A deleted tab's name box, still there at the next click, doesn't rename the tab now in its place.
    g_pfilter=6;g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.TabName6"))>=0);
    g_pedit.rows[asia].group=7;                                                                                     // a row in the tab after it
    PointsClick("DelTab");CHECK(g_pedit.ngroups==9 && g_pedit.gname[6]=="Tab 2" && RegFind(UIS("N.TabName6"))<0 && g_pedit.rows[asia].group==6);
    g_pedit.rows[asia].group=4;
    PointsClick("Flt1");CHECK(g_pedit.gname[6]=="Tab 2" && g_pfilter==0);
    PointsClick("AddTab");CHECK(g_pedit.ngroups==10 && g_pedit.gname[9]=="Tab 4");
    CHECK(g_pedit.ngroups==10);PointsClick("AddTab");CHECK(g_pedit.ngroups==10 && g_status.find("Up to 4")==0);
    g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.AddTab"))<0);
    g_ptab=0;g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.Grp9"))>=0);g_ptab=1;g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("N.TfG9"))>=0);
    CHECK(PointsPanelHeight()>=U(355+4*26));
    PointsClick("OK");CHECK(!g_peditor && g_pcfg.ngroups==10 && g_pcfg.taken_by==2);
    {FPPointConfig r;CHECK(FPPReadFile("mem171p.points",r) && r.ngroups==10 && r.gname[9]=="Tab 4");}
    g_pcfg=pc;g_pact=pc;g_pocc_n=0;
   }


   // ==== 1.71.02: price points -- taken lines cast forward a number of trading days, or kept on until
   // the look back drops their day (at the end of a trading day, 17:00 New York)
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_first_bar=0;g_chart.clear();
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem1712.pts";g_disk.erase("mem1712.pts");g_pocc_n=0;PPClearSel();
    long dtue=FPDaysFromCivil(2026,11,17);
    FPPointConfig pc;FPPDefaults(pc);int lon=FindRow(pc,"London");
    CHECK(FPP_SCHEMA==5 && pc.taken_cast==5 && pc.taken_end==0 && pc.end_taken);
    // ---- the five choices in Parameters, and a row's own
    {FPPoint p=pc.rows[lon];g_pact=pc;
     for(int k=0;k<5;k++){g_pact.taken_end=k;p.ends=0;CHECK(FPPEndMode(p)==k);}
     g_pact.taken_end=0;p.ends=5;CHECK(FPPEndMode(p)==3);p.ends=6;CHECK(FPPEndMode(p)==4);p.ends=2;CHECK(FPPEndMode(p)==-1);
     p.ends=0;g_pact.taken_end=4;g_pact.end_taken=false;CHECK(FPPEndMode(p)==-1);}
    // ---- where they end: cast forward from the trading day of the take, weekends skipped
    g_pact=pc;g_pact.taken_cast=2;
    CHECK(FPPTakenEnd(SV(2026,11,17,13,5),3)==SV(2026,11,19,17,0));                                               // Tuesday: Thursday 17:00
    CHECK(FPPTakenEnd(SV(2026,11,20,10,0),3)==SV(2026,11,24,17,0));                                               // Friday: Tuesday
    g_pact.taken_cast=1;CHECK(FPPTakenEnd(SV(2026,11,17,18,0),3)==SV(2026,11,19,17,0));                          // after 17:00: Wednesday's day
    CHECK(FPPTakenEnd(SV(2026,11,17,13,5),4)==(datetime)FP_FAR_FUTURE && FPPTakenEnd(SV(2026,11,17,13,5),0)==SV(2026,11,17,13,5));
    // ---- drawn: Tuesday's London high, taken at 13:05
    auto Line=[&](int occ,int part)->int{for(int k=0;k<g_ppline_n;k++)if(g_ppline[k].occ==occ && g_ppline[k].part==part)return k;return -1;};
    auto Build=[&](int days){g_pcfg.days_back=days;g_pact=g_pcfg;g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}};
    g_xy_t0=SV(2026,11,17,0,0);
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_pcfg=pc;Build(3);
    int l=OccOf(lon,dtue),yy=0,xt=0,xc=0;CHECK(l>=0 && g_pocc[l].tk[0]==SV(2026,11,17,13,5));
    XY(SV(2026,11,17,13,5),1.105,xt,yy);
    {int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==xt && g_ppline[k].taken);}                                     // at the take
    g_pact.taken_end=4;g_dirty=true;Render();
    {int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==g_width-1 && g_ppline[k].taken && g_ppline[k].alpha<255);}    // kept on, drawn as taken
    g_pact.taken_show=2;g_dirty=true;Render();{int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==g_width-1 && g_ppline[k].alpha==255);}
    g_pact.taken_show=1;g_dirty=true;Render();CHECK(Line(l,0)<0);                                                 // Hide: hidden as before
    g_pact.taken_show=0;
    // Cast forward 2 trading days: the right edge while Thursday 17:00 is still to come, then there.
    g_pact.taken_end=3;g_pact.taken_cast=2;g_dirty=true;Render();{int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==g_width-1);}
    g_test_now=SV(2026,11,20,12,0);PPMakeBars(g_test_now);g_pcfg=g_pact;Build(4);
    l=OccOf(lon,dtue);XY(SV(2026,11,19,17,0),1.105,xc,yy);
    {int k=l>=0?Line(l,0):-1;CHECK(k>=0 && g_ppline[k].x1==xc && g_ppline[k].taken);}
    // A row's own choice, whatever Parameters says.
    g_pact.taken_end=0;g_pact.rows[lon].ends=5;g_dirty=true;Render();{int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==xc);}
    g_pact.rows[lon].ends=6;g_dirty=true;Render();{int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==g_width-1);}
    g_pact.rows[lon].ends=0;g_dirty=true;Render();{int k=Line(l,0);CHECK(k>=0 && g_ppline[k].x1==xt);}
    // The hover info says where a taken line runs to.
    {MQLArr<string> ln;color c=clrNONE;g_pact.taken_end=3;PPTip(l,0,ln,c);std::vector<string> v3(ln.v.begin(),ln.v.end());
     CHECK(PPHasLine(v3,"Runs\tCast forward 2 trading days (to Fri 00:00)"));
     g_pact.taken_end=4;PPTip(l,0,ln,c);std::vector<string> v4(ln.v.begin(),ln.v.end());CHECK(PPHasLine(v4,"Runs\tUntil its day leaves the look back"));
     g_pact.taken_end=1;PPTip(l,0,ln,c);std::vector<string> v1(ln.v.begin(),ln.v.end());CHECK(PPHasLine(v1,"Runs\tTo the end of that day"));
     g_pact.taken_end=0;PPTip(l,0,ln,c);std::vector<string> v0(ln.v.begin(),ln.v.end());
     bool runs=false;for(auto& q:v0)if(q.rfind("Runs\t",0)==0)runs=true;CHECK(!runs);
     g_pact.taken_end=4;g_pocc[l].pflags[FPPTarget(g_pact.rows[lon].kind,0)]|=8;PPTip(l,0,ln,c);std::vector<string> vf(ln.v.begin(),ln.v.end());
     runs=false;for(auto& q:vf)if(q.rfind("Runs\t",0)==0)runs=true;CHECK(!runs && PPHasLine(vf,"Rayed forward to the right edge"));   // rayed: says that instead
     g_pocc[l].pflags[FPPTarget(g_pact.rows[lon].kind,0)]&=~8;}
    // ---- kept on until the look back drops its day: at the end of a trading day (17:00 New York)
    {g_pcfg=pc;g_pcfg.taken_end=4;g_pcfg.days_back=2;g_pact=g_pcfg;
     g_test_now=SV(2026,11,18,16,59);PPMakeBars(g_test_now);g_pocc_dirty=true;
     ulong tk=90000000;for(int f=0;f<3;f++){tk+=1000;PPTick(tk);}for(int f=0;f<40;f++){g_dirty=true;Render();}
     l=OccOf(lon,dtue);CHECK(l>=0 && g_pocc[l].tk[0]==SV(2026,11,17,13,5));
     {int k=l>=0?Line(l,0):-1;CHECK(k>=0 && g_ppline[k].x1==g_width-1 && g_ppline[k].taken);}
     g_test_now=SV(2026,11,18,17,1);tk+=1000;PPTick(tk);g_dirty=true;Render();
     CHECK(OccOf(lon,dtue)<0 && OccOf(lon,dtue+1)>=0);}                                                           // Tuesday's gone, Wednesday's kept
    // ---- the window: the choices, the days, a row's own
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);
    g_pcfg=pc;g_pstore="mem1712p.points";g_disk.erase("mem1712p.points");OpenPoints();g_ptab=0;g_ui_dirty=true;BuildUI();
    CHECK(RegFind(UIS("N.TakenEnd3"))>=0 && RegFind(UIS("N.TakenEnd4"))>=0 && RegFind(UIS("N.CastDn"))>=0 && RegFind(UIS("N.CastUp"))>=0);
    CHECK(g_texts[UIS("N.TakenEnd3")]=="Cast forward" && g_texts[UIS("N.TakenEnd4")]=="Look back");
    CHECK(g_texts[UIS("N.TCastV")]=="5 trading days past the day a line was taken");
    PointsClick("TakenEnd4");CHECK(g_pedit.taken_end==4 && g_pact.taken_end==4);PointsClick("TakenEnd3");CHECK(g_pedit.taken_end==3);
    PointsClick("CastUp");CHECK(g_pedit.taken_cast==6 && g_pact.taken_cast==6);
    for(int k=0;k<10;k++)PointsClick("CastDn");CHECK(g_pedit.taken_cast==1);
    g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("N.TCastV")]=="1 trading day past the day a line was taken");
    g_pedit.taken_cast=60;PointsClick("CastUp");CHECK(g_pedit.taken_cast==60);
    // Parameters fits above the window's buttons, at the fewest table rows (the shortest window), with
    // tabs of your own too.
    {int kr=g_rows;g_rows=6;FPPointConfig kp=g_pedit;
     for(int ng=6;ng<=10;ng+=4)
       {
        g_pedit=kp;for(int k=6;k<ng;k++)PPAddTab();g_ptab=0;g_ui_dirty=true;BuildUI();
        int t=RegFind(UIS("N.Test")),ok=RegFind(UIS("N.OK"));
        CHECK(g_pedit.ngroups==ng && t>=0 && ok>=0 && g_reg[t].y+g_reg[t].h+U(4)<=g_reg[ok].y);
       }
     g_rows=kr;g_pedit=kp;}
    g_pedit=pc;g_pfilter=-1;g_ptab=3;
    for(int pg=0;pg<8;pg++){g_ppage=pg;g_ui_dirty=true;BuildUI();if(RegFind(UIS("N.Ends26"))>=0)break;}                // London's page
    PointsClick("Ends26");CHECK(g_popup==23 && g_popup_items==7);DropdownChoice(4);ClosePopup();CHECK(g_pedit.rows[25].ends==5);
    g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("N.Ends26")]=="Cast v");
    PointsClick("Ends26");DropdownChoice(5);ClosePopup();CHECK(g_pedit.rows[25].ends==6);
    g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("N.Ends26")]=="Look back v");
    PointsClick("Ends26");DropdownChoice(0);ClosePopup();CHECK(g_pedit.rows[25].ends==0);
    ClosePoints();
    // ---- the file: schema 5 keeps the days; a 1.71.01 file (schema 4) reads with 5
    {FPPointConfig c=pc;c.taken_end=4;c.taken_cast=12;c.rows[lon].ends=6;c.rows[0].ends=5;
     CHECK(FPPWriteFile("t5.points",c));
     FPPointConfig r;CHECK(FPPReadFile("t5.points",r) && r.taken_end==4 && r.taken_cast==12 && r.rows[lon].ends==6 && r.rows[0].ends==5);
     FPPointConfig b=c;b.taken_cast=0;CHECK(!FPPWriteFile("bad.points",b));b.taken_cast=61;CHECK(!FPPWriteFile("bad.points",b));
     b=c;b.taken_end=5;CHECK(!FPPWriteFile("bad.points",b));b=c;b.rows[0].ends=7;CHECK(!FPPWriteFile("bad.points",b));
     FPPointConfig old=pc;old.taken_by=2;old.ngroups=7;old.gname[6]="Mine";
     WritePointsV1("v4.points",old,0,4);
     FPPointConfig o;o.taken_cast=33;CHECK(FPPReadFile("v4.points",o) && o.taken_cast==5 && o.taken_by==2 && o.ngroups==7 && o.gname[6]=="Mine");}
    g_pcfg=pc;g_pact=pc;g_pocc_n=0;
   }

   // ==== 1.71.02: zones -- lines kept on until the look back (Days back) drops the zone's day
   {
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_view_scale=2;g_view_max=1.2;g_cull_ok=false;g_drag=0;g_prev_down=false;g_first_bar=0;g_chart.clear();
    g_pact.enabled=false;g_psel_uid=0;PPClearSel();
    g_zlflag_store="mem1712.zln";g_disk.erase(g_zlflag_store);g_zlflag_n=0;
    long t16=FPDaysFromCivil(2026,11,16);
    FPZoneConfig zc;FPZoneDefaults(zc,false);int lz=FindZone(zc,"London KZ");
    for(int q=0;q<zc.count;q++)zc.zones[q].enabled=q==lz;
    zc.zones[lz].box=true;zc.zones[lz].midline=true;zc.zones[lz].ends=5;zc.zones[lz].open_line=5;
    // ---- the file keeps it (6 is refused)
    CHECK(FPZWriteFile("lb.zones",zc));
    {FPZoneConfig r;CHECK(FPZReadFile("lb.zones",r) && r.zones[lz].ends==5 && r.zones[lz].open_line==5);}
    {FPZoneConfig b=zc;b.zones[lz].ends=6;CHECK(!FPZWriteFile("bad.zones",b));b=zc;b.zones[lz].open_line=6;CHECK(!FPZWriteFile("bad.zones",b));}
    // ---- the options popup: Look back for both rows of choices, inside its wider frame
    g_zcfg=zc;OpenZones();ZoneMorePopup(lz);CHECK(g_popup==15);
    {bool inside=true;
     for(int k=0;k<6;k++)
       {int e=RegFind(Obj("Q.Ends"+IntegerToString(k))),q=RegFind(Obj("Q.Open"+IntegerToString(k)));
        if(e<0 || q<0 || g_reg[e].x+g_reg[e].w>g_popup_x+g_popup_w || g_reg[q].x+g_reg[q].w>g_popup_x+g_popup_w)inside=false;}
     int d=RegFind(Obj("Q.Done"));CHECK(inside && d>=0 && g_reg[d].x+g_reg[d].w<=g_popup_x+g_popup_w);
     CHECK(g_texts[Obj("Q.Ends5")]=="Look back" && g_texts[Obj("Q.Open5")]=="Look back");}
    ZonePopupClick(Obj("Q.Ends1"));CHECK(g_zedit.zones[lz].ends==1);ZonePopupClick(Obj("Q.Ends5"));CHECK(g_zedit.zones[lz].ends==5);
    ZonePopupClick(Obj("Q.Open2"));CHECK(g_zedit.zones[lz].open_line==2);ZonePopupClick(Obj("Q.Open5"));CHECK(g_zedit.zones[lz].open_line==5);
    ClosePopup();CloseZones();
    // ---- drawn: every line to the right edge, taken or not; takes are tracked and drawn faint
    g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=3;ZoneResolveBroker();
    g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);
    MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
    g_xy_t0=FPNYToServer(NY(2026,11,16,2,0),1,2)-200*60;                                                             // Monday's London KZ: x 198..378
    g_zocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
    auto VisOf=[&](int zone,long day){for(int q=0;q<g_zvis_n;q++){int o=g_zvis[q].occ;if(g_zocc[o].zone==zone && g_zocc[o].day==(int)day)return q;}return -1;};
    int v=VisOf(lz,t16);CHECK(v>=0);
    if(v>=0)
      {
       int o=g_zvis[v].occ,x1=g_zvis[v].x1,yh=g_zvis[v].yh,yl=g_zvis[v].yl;
       CHECK(g_zocc[o].scan_to>0);                                                                                    // its takes are looked for
       CHECK(g_zvis[v].xh==g_width-1 && g_zvis[v].xl==g_width-1 && g_zvis[v].xm==g_width-1 && g_zvis[v].xe==g_width-1);
       uchar la=(uchar)MathRound(255*MathMin(1.0,ZoneAlpha(o,1.0)));
       auto AlphaAt=[&](int y){uint a=0;for(auto& q:g_rects)if(!q.fill && q.y0<=y && y<=q.y1 && q.x0>x1+5 && q.x1<g_width-5)a=std::max(a,q.c>>24);return a;};
       // The high taken, the low not: the high drawn faint past the zone (the opening line, on the same
       // pixels here, switched off to see it).
       g_zact.zones[lz].open_line=0;
       g_zocc[o].hi_taken=g_zocc[o].te+3600;g_zocc[o].lo_taken=0;g_zocc[o].scan_to=g_test_now;
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       CHECK(g_zocc[o].lo_taken==0 && AlphaAt(yh)==(uint)(la*90/255) && AlphaAt(yl)==(uint)la);
       g_zact.zones[lz].ends=1;g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
       CHECK(AlphaAt(yh)==(uint)la);g_zact.zones[lz].ends=5;                                                         // Until taken: to the take, as set
       // New candles are read each second: one under the low takes it.
       {MqlRates r{};r.time=g_test_now+60;r.open=g_zocc[o].lo;r.close=g_zocc[o].lo;r.high=g_zocc[o].lo;r.low=g_zocc[o].lo-0.001;g_bars.push_back(r);
        g_zocc[o].scan_to=r.time;g_test_now+=90;ulong tk=95000000;ZoneTick(tk);CHECK(g_zocc[o].lo_taken==r.time);
        // The forming minute is read again: a take late in it counts.
        g_zocc[o].hi_taken=0;MqlRates f{};f.time=r.time+60;f.open=g_zocc[o].hi;f.close=g_zocc[o].hi;f.high=g_zocc[o].hi;f.low=g_zocc[o].hi-0.0002;
        g_bars.push_back(f);g_zocc[o].scan_to=f.time;g_test_now=f.time+20;tk+=1000;ZoneTick(tk);CHECK(g_zocc[o].hi_taken==0);
        g_bars.back().high=g_zocc[o].hi+0.0002;g_test_now=f.time+50;tk+=1000;ZoneTick(tk);CHECK(g_zocc[o].hi_taken==f.time);
        g_zocc[o].hi_taken=g_zocc[o].te+3600;}
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;CHECK(AlphaAt(yl)==(uint)(la*90/255));
       // Selected, a taken line reads at full strength.
       BeginMouse(x1+100,yh);EndMouse(x1+100,yh);CHECK(ZLSelValid() && g_zsel_part==0);
       g_rects.clear();g_rec=true;g_dirty=true;Render();g_rec=false;CHECK(AlphaAt(yh)==(uint)la);PPClearSel();
       g_zact.zones[lz].open_line=5;g_dirty=true;Render();
       // Its hover info: where it runs, and when price took it.
       {MQLArr<string> ln;color c=clrNONE;ZoneTip(o,5,ln,c);std::vector<string> vl(ln.v.begin(),ln.v.end());
        CHECK(PPHasLine(vl,"Runs\tUntil its day leaves Days back"));
        bool st=false;for(auto& q:vl)if(q.rfind("Status\tTaken ",0)==0)st=true;CHECK(st);
        ZoneTip(o,4,ln,c);std::vector<string> v4(ln.v.begin(),ln.v.end());CHECK(PPHasLine(v4,"Runs\tUntil its day leaves Days back"));}
       // Never culled while it is kept on: a view long after it.
       g_cull_ok=true;g_vt0=(datetime)FPNYToServer(NY(2026,11,17,9,0),1,2);g_vt1=g_vt0+3600;g_dirty=true;Render();
       CHECK(VisOf(lz,t16)>=0);
       g_zact.zones[lz].ends=0;g_zact.zones[lz].open_line=0;g_dirty=true;Render();CHECK(VisOf(lz,t16)<0);
       g_zact.zones[lz].ends=5;g_zact.zones[lz].open_line=5;g_cull_ok=false;
      }
    // ---- dropped with its day, at the end of a trading day (17:00 New York)
    {g_zact.days_back=2;ulong tk=96000000;
     g_test_now=(datetime)FPNYToServer(NY(2026,11,17,16,59),1,2);MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
     tk+=1000;ZoneTick(tk);for(int f=0;f<10;f++){g_dirty=true;Render();}CHECK(VisOf(lz,t16)>=0);
     g_test_now=(datetime)FPNYToServer(NY(2026,11,17,17,1),1,2);tk+=1000;ZoneTick(tk);for(int f=0;f<3;f++){g_dirty=true;Render();}
     CHECK(VisOf(lz,t16)<0 && VisOf(lz,t16+1)>=0);}                                                                // Monday's gone, Tuesday's kept
    // ---- takes over the zone's whole life: after its first week by the hour, then the minute (to 1.71.01
    // only the first week was looked at)
    {g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=20;ZoneResolveBroker();
     g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);
     g_bars.clear();
     for(long t=FPNYToServer(NY(2026,11,1,0,0),1,2);t<=(long)g_test_now;t+=60)
       {MqlRates r{};r.time=t;r.open=1.1005;r.close=1.1005;r.high=1.1006;r.low=1.1004;g_bars.push_back(r);}
     auto Set=[&](int d,int hh,int mm,double hi,double lo){long t=FPNYToServer(NY(2026,11,d,hh,mm),1,2);for(auto& b:g_bars)if(b.time==t){b.high=hi;b.low=lo;}};
     Set(2,3,0,1.1010,1.1004);Set(2,4,0,1.1006,1.0990);                                                           // Monday 2nd's London KZ: 1.0990 to 1.1010
     Set(12,10,23,1.1012,1.1004);                                                                                  // its high taken ten days on
     Set(13,14,30,1.1006,1.0999);                                                                                  // its 50% line (1.1000) the day after
     ZonesBuild();
     long d2=FPDaysFromCivil(2026,11,2);int o=-1;for(int q=0;q<g_zocc_n;q++)if(g_zocc[q].zone==lz && g_zocc[q].day==(int)d2)o=q;
     CHECK(o>=0);
     if(o>=0)
       {
        ZoneData(o,g_test_now);CHECK(g_zocc[o].state==1 && std::fabs(g_zocc[o].hi-1.1010)<1e-9 && std::fabs(g_zocc[o].lo-1.0990)<1e-9);
        for(int k=0;k<6;k++)ZoneExtend(o,g_test_now);
        CHECK(g_zocc[o].hi_taken==(datetime)FPNYToServer(NY(2026,11,12,10,23),1,2) && g_zocc[o].mid_taken==(datetime)FPNYToServer(NY(2026,11,13,14,30),1,2));
        CHECK(g_zocc[o].lo_taken==0 && g_zocc[o].scan_to>=g_test_now-60);                                         // read up to now
        // ... and on from there minute by minute (the last day isn't read by the hour).
        {MqlRates r{};r.time=g_test_now+300;r.open=1.1005;r.close=1.1005;r.high=1.1006;r.low=1.0985;g_bars.push_back(r);
         datetime keep=g_test_now;g_test_now=r.time+30;ZoneExtend(o,g_test_now);CHECK(g_zocc[o].lo_taken==r.time);
         g_bars.pop_back();g_test_now=keep;g_zocc[o].lo_taken=0;}
        // A low taken in the hours (no 50% line to look for here).
        {g_zact.zones[lz].midline=false;Set(11,8,15,1.0995,1.0985);
         g_zocc[o].hi_taken=0;g_zocc[o].lo_taken=0;g_zocc[o].mid_taken=0;g_zocc[o].mid_away=false;g_zocc[o].scan_to=0;
         for(int k=0;k<6;k++)ZoneExtend(o,g_test_now);
         CHECK(g_zocc[o].lo_taken==(datetime)FPNYToServer(NY(2026,11,11,8,15),1,2) && g_zocc[o].hi_taken==(datetime)FPNYToServer(NY(2026,11,12,10,23),1,2));
         Set(11,8,15,1.1006,1.1004);g_zact.zones[lz].midline=true;}
        // The 50% line over whole hours: an hour away from it counts as price having left it.
        {std::vector<MqlRates> keep=g_bars;
         long a=FPNYToServer(NY(2026,11,2,5,0),1,2),b=FPNYToServer(NY(2026,11,9,5,0),1,2),c=FPNYToServer(NY(2026,11,13,14,0),1,2);
         for(auto& q:g_bars)
           {
            if(((long)q.time>=a && (long)q.time<b) || ((long)q.time>=c && (long)q.time<c+3600)){q.low=1.0999;q.high=1.1006;}   // on it all along
            if(q.high>1.1010)q.high=1.1006;                                                                          // nothing else taken first
           }
         g_zocc[o].hi_taken=0;g_zocc[o].lo_taken=0;g_zocc[o].mid_taken=0;g_zocc[o].mid_away=false;g_zocc[o].scan_to=0;
         for(int k=0;k<6;k++)ZoneExtend(o,g_test_now);
         CHECK(g_zocc[o].mid_taken==(datetime)c && g_zocc[o].hi_taken==0);
         g_bars=keep;}
        // No minutes at all that far back (M1 and M5 both cut): the hour.
        g_zocc[o].hi_taken=0;g_zocc[o].lo_taken=0;g_zocc[o].mid_taken=0;g_zocc[o].mid_away=false;g_zocc[o].scan_to=0;
        g_m1_from=(datetime)FPNYToServer(NY(2026,11,14,0,0),1,2);g_m5_from=g_m1_from;
        for(int k=0;k<6;k++)ZoneExtend(o,g_test_now);
        CHECK(g_zocc[o].hi_taken==(datetime)FPNYToServer(NY(2026,11,12,10,0),1,2) && g_zocc[o].mid_taken==(datetime)FPNYToServer(NY(2026,11,13,14,0),1,2));
        g_m1_from=0;g_m5_from=0;
        // Without minutes that far back: the five-minute candle.
        g_zocc[o].hi_taken=0;g_zocc[o].mid_taken=0;g_zocc[o].mid_away=false;g_zocc[o].scan_to=0;
        g_m1_from=(datetime)FPNYToServer(NY(2026,11,14,0,0),1,2);
        for(int k=0;k<6;k++)ZoneExtend(o,g_test_now);
        CHECK(g_zocc[o].hi_taken==(datetime)FPNYToServer(NY(2026,11,12,10,20),1,2) && g_zocc[o].mid_taken==(datetime)FPNYToServer(NY(2026,11,13,14,30),1,2));
        g_m1_from=0;
        // No candles at all for a stretch (missing history): passed over, not stuck at.
        {std::vector<MqlRates> keep=g_bars,cut;
         long a=FPNYToServer(NY(2026,11,2,5,0),1,2),b=FPNYToServer(NY(2026,11,16,12,0),1,2);
         for(auto& q:g_bars)if(!((long)q.time>a && (long)q.time<b))cut.push_back(q);
         g_bars=cut;Set(17,9,0,1.1013,1.1004);                                                                       // taken in the last day
         g_zocc[o].hi_taken=0;g_zocc[o].mid_taken=0;g_zocc[o].mid_away=false;g_zocc[o].scan_to=0;
         for(int k=0;k<8;k++)ZoneExtend(o,g_test_now);
         CHECK(g_zocc[o].hi_taken==(datetime)FPNYToServer(NY(2026,11,17,9,0),1,2) && g_zocc[o].mid_taken==0);
         g_bars=keep;}
       }
    }
    g_zact.enabled=false;g_zcfg.enabled=false;
   }

   // ==== 1.71.03: price points -- a single time: every part of its candle
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_m5_from=0;g_first_bar=0;g_chart.clear();
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem1713.pts";g_disk.erase("mem1713.pts");g_pocc_n=0;PPClearSel();
    long dtue=FPDaysFromCivil(2026,11,17);
    FPPointConfig pc;FPPDefaults(pc);
    int mo=FindRow(pc,"Midnight open");
    CHECK(pc.rows[mo].kind==FPPK_OPEN && pc.rows[mo].len==60 && pc.rows[mo].parts==FPPP_O);
    for(int r=0;r<pc.count;r++)pc.rows[r].enabled=false;
    pc.rows[mo].enabled=true;pc.rows[mo].name="Ten";pc.rows[mo].hname="";pc.rows[mo].start=600;pc.rows[mo].end=600;
    // Tuesday's 10:00 hour: open 1.1010, high 1.1030 at 10:20, low 1.0980 at 10:40, close 1.1005.
    auto Bars=[&](datetime to){PPMakeBars(to);
       PPSetBar(2026,11,17,10,0,1.1010,1.1011,1.1009,1.1010);PPSetBar(2026,11,17,10,20,1.1010,1.1030,1.1009,1.1010);
       PPSetBar(2026,11,17,10,40,1.1000,1.1001,1.0980,1.1000);PPSetBar(2026,11,17,10,59,1.1005,1.1006,1.1004,1.1005);
       PPSetBar(2026,11,17,11,0,1.1005,1.1006,1.1004,1.1005);                       // at its close as it shuts: not yet a take
       PPSetBar(2026,11,17,11,30,1.1032,1.1035,1.1031,1.1033);};                    // a gap above its high: through it
    auto Build=[&](){g_pact=g_pcfg;g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}PPScanAll(g_test_now);};
    auto Line=[&](int occ,int part)->int{for(int k=0;k<g_ppline_n;k++)if(g_ppline[k].occ==occ && g_ppline[k].part==part)return k;return -1;};
    g_test_now=SV(2026,11,17,14,0);Bars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);
    // ---- its open alone (only O on): the opening price as before, taken from the open on
    g_pcfg=pc;g_pcfg.days_back=2;Build();
    int o=OccOf(mo,dtue);
    CHECK(o>=0 && !FPPCandle(g_pact.rows[mo]) && g_pocc[o].ts==g_pocc[o].te && std::fabs(g_pocc[o].op-1.1010)<1e-9 && FPPTakeableOf(g_pocc[o],FPPK_OPEN)==(1<<4));
    CHECK(g_pocc[o].tk[4]==SV(2026,11,17,10,20));                                                                   // left at 10:01, back at 10:20
    // ---- with H, L, C, CE and quadrants on: the candle from 10:00, an hour long
    g_pcfg.rows[mo].parts=FPPP_O|FPPP_H|FPPP_L|FPPP_C|FPPP_CE|FPPP_Q;Build();
    o=OccOf(mo,dtue);
    CHECK(o>=0 && FPPCandle(g_pact.rows[mo]) && g_pocc[o].te==g_pocc[o].ts+3600 && g_pocc[o].state==1 && !g_pocc[o].live);
    CHECK(std::fabs(g_pocc[o].op-1.1010)<1e-9 && std::fabs(g_pocc[o].hi-1.1030)<1e-9 && std::fabs(g_pocc[o].lo-1.0980)<1e-9 && std::fabs(g_pocc[o].cl-1.1005)<1e-9);
    CHECK(FPPAnchor(g_pocc[o],FPPK_OPEN,0)==SV(2026,11,17,10,20) && FPPAnchor(g_pocc[o],FPPK_OPEN,1)==SV(2026,11,17,10,40)
          && FPPAnchor(g_pocc[o],FPPK_OPEN,4)==SV(2026,11,17,10,0) && FPPAnchor(g_pocc[o],FPPK_OPEN,5)==SV(2026,11,17,11,0));
    CHECK(FPPTakeableOf(g_pocc[o],FPPK_OPEN)==FPPTakeable(FPPK_PERIOD));
    // Taken from its close on: the high by a candle trading above it (11:30, all of it above); the open and the
    // close once price has left them and comes back (12:30); the CE when price is at it (11:00); not the low.
    CHECK(g_pocc[o].tk[0]==SV(2026,11,17,11,30) && g_pocc[o].tk[1]==0 && g_pocc[o].tk[4]==SV(2026,11,17,12,30) && g_pocc[o].tk[5]==SV(2026,11,17,12,30));
    CHECK(g_pocc[o].tk[2]==SV(2026,11,17,11,0) && g_pocc[o].tk[6]==0 && g_pocc[o].tk[7]==SV(2026,11,17,12,30));      // 25% (1.09925) not reached
    // Drawn from where each formed; no box, no octants here.
    {g_dirty=true;Render();
     int xh=0,xo=0,xc=0,y=0;XY(SV(2026,11,17,10,20),1.103,xh,y);XY(SV(2026,11,17,10,0),1.101,xo,y);XY(SV(2026,11,17,11,0),1.1005,xc,y);
     int h=Line(o,0),op=Line(o,4),c=Line(o,5);
     CHECK(h>=0 && Line(o,1)>=0 && op>=0 && c>=0 && Line(o,2)>=0 && Line(o,6)>=0 && Line(o,7)>=0 && Line(o,8)<0);
     CHECK(h>=0 && op>=0 && c>=0 && g_ppline[h].x0==xh && g_ppline[op].x0==xo && g_ppline[c].x0==xc);}
    // Named: the open by its line name (else the row's name), the rest by the row's name.
    CHECK(FPPPartName(g_pact.rows[mo],0)=="Ten high" && FPPPartName(g_pact.rows[mo],1)=="Ten low" && FPPPartName(g_pact.rows[mo],5)=="Ten close" && FPPPartName(g_pact.rows[mo],4)=="Ten");
    g_pact.rows[mo].hname="10 O";CHECK(FPPPartName(g_pact.rows[mo],4)=="10 O" && FPPPartName(g_pact.rows[mo],0)=="Ten high");g_pact.rows[mo].hname="";
    {MQLArr<string> ln;color c=clrNONE;PPTip(o,0,ln,c);std::vector<string> v(ln.v.begin(),ln.v.end());
     CHECK(!v.empty() && v[0]=="Ten high" && PPHasLine(v,"Candle\t17:00 to 18:00"));
     g_zact.clock=1;PPTip(o,0,ln,c);v.assign(ln.v.begin(),ln.v.end());CHECK(PPHasLine(v,"Candle\t10:00 to 11:00 New York"));g_zact.clock=0;}
    // ---- while the candle forms: its open, high and low so far; its close, CE and quadrants once it has closed
    g_test_now=SV(2026,11,17,10,30);Bars(g_test_now);g_pocc_n=0;Build();o=OccOf(mo,dtue);                     // (the clock set back: read afresh)
    CHECK(o>=0 && g_pocc[o].live && std::fabs(g_pocc[o].hi-1.1030)<1e-9);
    {g_dirty=true;Render();CHECK(Line(o,0)>=0 && Line(o,4)>=0 && Line(o,5)<0 && Line(o,2)<0 && Line(o,6)<0);
     MQLArr<string> ln;color c=clrNONE;PPTip(o,0,ln,c);std::vector<string> v(ln.v.begin(),ln.v.end());CHECK(PPHasLine(v,"Status\tForming (candle still open)"));}
    // ---- the window: every part of a single time; its candle's length in its options
    g_test_now=SV(2026,11,17,14,0);Bars(g_test_now);
    g_pcfg=pc;g_pstore="mem1713p.points";g_disk.erase("mem1713p.points");OpenPoints();g_ptab=3;g_pfilter=-1;
    string ks=PPKey(mo);
    for(int pg=0;pg<8;pg++){g_ppage=pg;g_ui_dirty=true;BuildUI();if(RegFind(UIS("N.More"+ks))>=0)break;}
    CHECK(RegFind(UIS("N.P16_"+ks))>=0 && RegFind(UIS("N.P1_"+ks))>=0 && RegFind(UIS("N.P2_"+ks))>=0 && RegFind(UIS("N.P32_"+ks))>=0);
    CHECK(RegFind(UIS("N.P4_"+ks))>=0 && RegFind(UIS("N.P64_"+ks))>=0 && RegFind(UIS("N.P128_"+ks))>=0 && RegFind(UIS("N.P8_"+ks))<0);
    g_pocc_dirty=false;PointsClick("P1_"+ks);CHECK((g_pedit.rows[mo].parts&FPPP_H)!=0 && g_pocc_dirty);              // now a candle: read again
    g_ui_dirty=true;BuildUI();PointsClick("More"+ks);
    CHECK(g_popup==16 && RegFind(Obj("Q.Cdl60"))>=0 && RegFind(Obj("Q.Cdl240"))>=0 && g_texts[Obj("Q.K1")]=="Candle");
    CHECK(g_popup_h==U(PointMoreHeight(g_pedit.rows[mo])) && RegFind(Obj("Q.Done"))>=0);
    {int d=RegFind(Obj("Q.Done")),hl=RegFind(Obj("Q.HidL"));CHECK(d>=0 && hl>=0 && g_reg[hl].y+U(22)<=g_reg[d].y);}  // its last row above Done
    g_pocc_dirty=false;PPPopupClick(Obj("Q.Cdl15"));CHECK(g_pedit.rows[mo].len==15 && g_pact.rows[mo].len==15 && g_pocc_dirty);ClosePopup();
    {g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}int q=OccOf(mo,dtue);
     CHECK(q>=0 && g_pocc[q].te==g_pocc[q].ts+900 && std::fabs(g_pocc[q].hi-1.1011)<1e-9);}                         // 10:00 to 10:15
    // A candle given a different end: a range again, keeping the parts a range has.
    {g_pedit.rows[mo].parts=FPPP_O|FPPP_H|FPPP_L|FPPP_C|FPPP_Q;g_pp_kept_uid=0;PPMakeRange(mo,660);
     CHECK(g_pedit.rows[mo].kind==FPPK_WINDOW && g_pedit.rows[mo].end==660 && g_pedit.rows[mo].parts==(FPPP_H|FPPP_L|FPPP_Q));
     g_pedit.rows[mo]=pc.rows[mo];}
    // A range made a candle in its options: an hour long, its open.
    {int lon=FindRow(g_pedit,"London");g_pedit.rows[lon].len=30;
     g_ui_dirty=true;BuildUI();PointMorePopup(lon);PPPopupClick(Obj("Q.K1"));
     CHECK(g_pedit.rows[lon].kind==FPPK_OPEN && g_pedit.rows[lon].parts==FPPP_O && g_pedit.rows[lon].len==60);ClosePopup();}
    ClosePoints();
    // ---- the file keeps a candle's parts and length; a box is refused
    {FPPointConfig c=pc;c.rows[mo].parts=FPPP_O|FPPP_H|FPPP_L|FPPP_C|FPPP_Q|FPPP_E|FPPP_CE;c.rows[mo].len=15;
     CHECK(FPPWriteFile("c13.points",c));FPPointConfig r;CHECK(FPPReadFile("c13.points",r) && r.rows[mo].parts==c.rows[mo].parts && r.rows[mo].len==15);
     c.rows[mo].parts|=FPPP_BOX;CHECK(!FPPWriteFile("bad.points",c));}
    g_pcfg=pc;g_pact=pc;g_pocc_n=0;
   }

   // ==== 1.71.03: the Origin button -- scrolls the chart to where a line formed
   {
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=600;g_tf=4;g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_m5_from=0;g_first_bar=0;
    g_psel_uid=0;g_pflag_n=0;g_pflag_store="mem1713o.pts";g_disk.erase("mem1713o.pts");g_pocc_n=0;PPClearSel();
    g_zlflag_store="mem1713o.zln";g_disk.erase(g_zlflag_store);g_zlflag_n=0;g_flflag_store="mem1713o.lvl";g_disk.erase(g_flflag_store);g_flflag_n=0;
    // The chart: M5 candles from Monday 00:00 to Tuesday 14:00 New York, newest first.
    g_chart.clear();
    for(long t=SV(2026,11,17,14,0);t>=SV(2026,11,16,0,0);t-=300){MqlRates r{};r.time=t;r.open=1.1;r.high=1.1001;r.low=1.0999;r.close=1.1;g_chart.push_back(r);}
    g_fake_visible_bars=40;
    auto Expect=[&](datetime t){int sh=iBarShift(_Symbol,PERIOD_CURRENT,t,false);return -(int)MathMax(0,sh-g_fake_visible_bars/2);};
    long dtue=FPDaysFromCivil(2026,11,17),t16=dtue-1;
    // ---- a price point: Tuesday's London high (05:12)
    {FPPointConfig pc;FPPDefaults(pc);int lon=FindRow(pc,"London");
     for(int r=0;r<pc.count;r++)pc.rows[r].enabled=r==lon;
     g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);
     g_pcfg=pc;g_pcfg.days_back=2;g_pact=g_pcfg;g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}
     int l=OccOf(lon,dtue),k=-1;CHECK(l>=0);
     for(int q=0;q<g_ppline_n;q++)if(g_ppline[q].occ==l && g_ppline[q].part==0)k=q;
     CHECK(k>=0);
     if(k>=0)
       {
        int x=(g_ppline[k].x0+g_ppline[k].x1)/2,y=g_ppline[k].y;
        g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);CHECK(PPSelValid() && g_psel_part==0);
        g_ui_dirty=true;BuildUI();
        int go=RegFind(UIS("X.Go")),row=RegFind(UIS("X.Row"));
        CHECK(go>=0 && row>=0 && g_texts[UIS("X.Go")]=="Origin" && g_reg[go].x>g_reg[row].x && g_pchip_w==312 && RegFind(UIS("X.Reset"))<0);   // 1.72: Stats follows Origin
        CHECK(go>=0 && HitPointChip(g_reg[go].x+U(5),g_reg[go].y+U(5)));
        int n0=g_nav_calls;g_autoscroll=true;Click(UIS("X.Go"));
        datetime a=SV(2026,11,17,5,12);
        CHECK(g_nav_calls==n0+1 && g_nav_pos==(int)CHART_END && g_nav_shift==Expect(a) && g_nav_shift<0 && !g_autoscroll);
        CHECK(!PPSelValid() && g_status=="Where it formed: Tue 12:12.");
        // With an end dragged by hand the Reset end button follows Origin.
        g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);
        g_pocc[l].pend[0]=SV(2026,11,17,13,0);g_ui_dirty=true;BuildUI();
        int rs=RegFind(UIS("X.Reset"));go=RegFind(UIS("X.Go"));
        CHECK(rs>=0 && go>=0 && g_reg[rs].x>g_reg[go].x && g_pchip_w==378);
        g_pocc[l].pend[0]=0;PPClearSel();
       }
     g_pact.enabled=false;g_pcfg.enabled=false;g_pocc_n=0;}
    // ---- a zone line: Monday's London KZ high; the zone starts at 02:00
    {FPZoneConfig zc;FPZoneDefaults(zc,false);int lz=FindZone(zc,"London KZ");
     for(int q=0;q<zc.count;q++)zc.zones[q].enabled=q==lz;
     zc.zones[lz].box=true;zc.zones[lz].ends=0;zc.zones[lz].open_line=0;
     g_zcfg=zc;g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=3;ZoneResolveBroker();
     g_test_now=(datetime)FPNYToServer(NY(2026,11,17,10,15),1,2);
     MakeBars(FPNYToServer(NY(2026,11,14,0,0),1,2),(long)g_test_now);
     g_xy_t0=FPNYToServer(NY(2026,11,16,2,0),1,2)-200*60;
     g_zocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
     int v=-1;for(int q=0;q<g_zvis_n;q++){int oc=g_zvis[q].occ;if(g_zocc[oc].zone==lz && g_zocc[oc].day==(int)t16)v=q;}
     CHECK(v>=0);
     if(v>=0)
       {
        int x0=g_zvis[v].x0,yh=g_zvis[v].yh,oc=g_zvis[v].occ;
        g_fake_ticks+=1000;BeginMouse(x0+50,yh);EndMouse(x0+50,yh);CHECK(ZLSelValid() && g_zsel_part==0);
        g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.Go"))>=0 && g_pchip_w==312);
        int n0=g_nav_calls;g_autoscroll=true;Click(UIS("X.Go"));
        CHECK(g_nav_calls==n0+1 && g_nav_shift==Expect(g_zocc[oc].ts) && !g_autoscroll && !ZLSelValid());
        CHECK(g_status=="Where London KZ starts: Mon 09:00.");
       }
     g_zact.enabled=false;g_zcfg.enabled=false;g_zocc_n=0;}
    // ---- a Fib level: the drawing's first anchor, wherever it was drawn from; the drawing stays selected
    {g_xy_t0=SV(2026,11,17,0,0);g_count=1;MakeFib(g_sets[0],778,"Origin fib",false,PERIOD_M5);
     g_sets[0].ta=SV(2026,11,17,9,0);g_sets[0].tb=SV(2026,11,17,7,0);g_sets[0].left=g_sets[0].tb;g_sets[0].right=g_sets[0].ta;   // drawn right to left
     g_dirty=true;Render();CHECK(g_geo[0].valid);
     int ky=g_geo[0].ly[1],kx=(g_geo[0].xl+g_geo[0].xr)/2;
     g_fake_ticks+=1000;BeginMouse(kx,ky);EndMouse(kx,ky);CHECK(g_selected==0 && FLSelValid());
     g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.Go"))>=0);
     int n0=g_nav_calls;g_autoscroll=true;Click(UIS("X.Go"));
     CHECK(g_nav_calls==n0+1 && g_nav_shift==Expect(SV(2026,11,17,7,0)) && !g_autoscroll && !FLSelValid() && g_selected==0);
     CHECK(g_status=="First anchor of Origin fib: Tue 14:00.");
     // The list's go-to still centres a drawing (between its anchors) and selects it.
     g_selected=-1;n0=g_nav_calls;GoTo(0);CHECK(g_nav_calls==n0+1 && g_nav_shift==Expect(SV(2026,11,17,8,0)) && g_selected==0);
     // Before the chart's first candle: nothing moves, and the status says so.
     n0=g_nav_calls;CHECK(!ScrollTo(SV(2026,11,10,0,0)) && g_nav_calls==n0 && g_status.find("No chart history")==0);
     g_count=0;g_selected=-1;PPClearSel();}
    g_chart.clear();g_fake_visible_bars=0;g_autoscroll=true;
   }

   // ==== 1.72: line stats -- how price behaved at a line, in a window of its own
   {
    g_tf_real=true;
    g_zact.enabled=false;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    g_owner=true;g_hidden=false;g_editor=false;g_zeditor=false;g_reditor=false;g_peditor=false;g_list=false;g_popup=0;g_count=0;g_selected=-1;
    g_width=1000;g_height=700;g_tf=TFIndex(PERIOD_H1);g_cull_ok=false;g_view_scale=0;g_view_max=1.2;g_m1_from=0;g_m5_from=0;g_first_bar=0;
    g_psel_uid=0;g_pflag_n=0;g_pocc_n=0;PPClearSel();g_lsstore="mem172.stats";g_disk.erase(g_lsstore);LSDefaults172(g_lscfg);
    // ---- the rules match the approved prototype exactly on its sample: every test, gap, near miss, role and verdict
    {LSSampleBars();FPLSConfig c;LSDefaults172(c);
     std::string pips=LSDump(c);CHECK(pips==LS_PROTO_PIPS);
     c.band_mode=1;std::string atr=LSDump(c);CHECK(atr==LS_PROTO_ATR);
     if(pips!=LS_PROTO_PIPS || atr!=LS_PROTO_ATR)
       {std::string e=pips==LS_PROTO_PIPS?atr:pips,w=pips==LS_PROTO_PIPS?LS_PROTO_ATR:LS_PROTO_PIPS;size_t i=0;while(i<e.size() && i<w.size() && e[i]==w[i])i++;
        std::printf("dump differs at %zu: got [%s] want [%s]\n",i,e.substr(i>40?i-40:0,120).c_str(),w.substr(i>40?i-40:0,120).c_str());}}
    // ---- the rules on hand-made M15 candles, a line at 1.1000 (band 1 pip, decided at 2)
    FPLSConfig c;LSDefaults172(c);const double L=1.1;
    static FPLSSlot s;
    // a touch from below, closed back: one bearish rejection, how far price got away, nothing after
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.09995,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.armed==1 && s.side0==-1 && s.ntest==1 && s.t[0].out==FPLS_HELD && s.t[0].dir==-1 && s.t[0].kind==FPLS_TOUCH && s.t[0].start==2 && s.t[0].decide==2);
     CHECK(LSNear(s.t[0].depth,-0.5) && LSNear(s.t[0].react,25) && s.t[0].peak==3 && s.t[0].peak_bars==1 && s.t[0].back_bars==-1 && s.t[0].next==-1);
     CHECK(LSNear(s.t[0].risk,1) && LSNear(s.t[0].rmult,25) && s.nrole==1 && s.role[0].role==-1 && s.role[0].brk==-1);}
    // tests start only once price has left the line it formed at
    {LSMake(s,{{1.0995,1.1000,1.0994,1.0999},{1.0999,1.1000,1.0997,1.0998},{1.0998,1.0999,1.0980,1.0985},{1.0985,1.0999,1.0984,1.0990}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);CHECK(s.armed==3 && s.side0==-1 && s.ntest==1 && s.t[0].start==3);}
    // closed through, then straight back on the next candle: one rejection, a reversed trade-through
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0995,1.1030,1.0994,1.1025},{1.1025,1.1028,1.0970,1.0975},{1.0975,1.0980,1.0950,1.0955}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ntest==1 && s.t[0].out==FPLS_HELD && s.t[0].kind==FPLS_REVERSED && s.t[0].dir==-1 && s.t[0].tt==1 && s.t[0].back==2 && s.t[0].decide==2 && s.t[0].end==2);
     CHECK(LSNear(s.t[0].tt_by,25) && LSNear(s.t[0].back_by,25) && LSNear(s.t[0].depth,30) && s.nrole==1);}
    // closed through and held: a trade-through that flips the role; the retest from above holds as support
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0995,1.1030,1.0994,1.1025},{1.1025,1.1035,1.1020,1.1030},{1.1030,1.1031,1.0999,1.1010},{1.1010,1.1040,1.1008,1.1035}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ntest==2 && s.t[0].out==FPLS_BROKE && s.t[0].dir==1 && s.t[0].decide==1 && LSNear(s.t[0].close_by,25) && s.t[0].next==FPLS_HELD);
     CHECK(s.t[1].out==FPLS_HELD && s.t[1].from==1 && s.t[1].dir==1 && s.t[1].start==3);
     CHECK(s.nrole==2 && s.role[0].role==-1 && s.role[0].brk==0 && s.role[0].i1==1 && s.role[1].role==1 && s.role[1].t0==1 && s.role[1].brk==-1);}
    // closed through on the last candle: open until the next one closes
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0995,1.1030,1.0994,1.1025}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);CHECK(s.ntest==1 && s.t[0].out==FPLS_OPEN && s.t[0].decide==-1 && s.t[0].end==1);}
    // through by a gap (no candle at the band) and held: a trade-through by a gap
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.1020,1.1030,1.1015,1.1025},{1.1025,1.1035,1.1020,1.1030}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);CHECK(s.ntest==1 && s.t[0].out==FPLS_BROKE && s.t[0].gap && s.t[0].touches==0);}
    // the decision distance is a setting of its own: at 2 pips a close 1.5 pips away doesn't decide, at 1 it does
    {std::vector<std::array<double,4>> k={{1.0990,1.1000,1.0975,1.0980},{1.0980,1.09995,1.0979,1.09985},{1.09985,1.0999,1.0990,1.0995}};
     LSMake(s,k,c);LSAnalyse(s,L,L,LSPip(),c,true);CHECK(s.ntest==1 && s.t[0].decide==2 && s.t[0].bars==2);
     FPLSConfig d=c;d.decide_pips=1;LSMake(s,k,d);LSAnalyse(s,L,L,LSPip(),d,true);
     CHECK(s.ntest==2 && s.t[0].decide==1 && s.t[0].bars==1 && s.t[1].start==2 && s.t[1].decide==2);}   // the next candle reaches the band again: a test of its own
    // a zone (bottom 1.0990, top 1.1010): touched from below and held; later closed through its top and held there
    {LSMake(s,{{1.0965,1.0975,1.0960,1.0970},{1.0970,1.0995,1.0968,1.0985},{1.0985,1.1020,1.0984,1.1005},{1.1005,1.1022,1.1004,1.1020},{1.1020,1.1032,1.1018,1.1030}},c);
     LSAnalyse(s,1.0990,1.1010,LSPip(),c,true);
     CHECK(s.ntest==2 && s.t[0].out==FPLS_HELD && s.t[0].kind==FPLS_TOUCH && LSNear(s.t[0].depth,5) && LSNear(s.t[0].through,-15));
     CHECK(s.t[1].out==FPLS_BROKE && s.t[1].start==2 && s.t[1].decide==3 && LSNear(s.t[1].close_by,10));}
    // back-to-back rejections (a reversed trade-through among them); a trade-through ends the run
    {static FPLSSlot r;r.t.v.clear();r.ntest=4;r.t.v.resize(4);
     int out[]={FPLS_HELD,FPLS_HELD,FPLS_BROKE,FPLS_HELD},dir[]={-1,-1,1,1};
     for(int q=0;q<4;q++){LSClearTest(r.t[q]);r.t[q].out=out[q];r.t[q].dir=dir[q];}
     r.t[1].tt=5;FPLSRun runs[1];MQLArr<FPLSRun> rv;int n=LSRuns(r,rv);
     CHECK(n==2 && rv[0].dir==-1 && rv[0].first==0 && rv[0].len==2 && rv[0].next==FPLS_BROKE && rv[1].first==3 && rv[1].len==1 && rv[1].next==-1);
     CHECK(LSCurrentRun(r,rv,n)==1);
     r.t[3].out=FPLS_OPEN;n=LSRuns(r,rv);CHECK(n==1 && LSCurrentRun(r,rv,n)==0);(void)runs;}
    // a structure shift counts only before price closes back through the line: here it closes through first
    {LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0990,1.0970,1.0975},{1.0975,1.0978,1.0960,1.0970},{1.0970,1.0985,1.0965,1.0982},
               {1.0982,1.09995,1.0980,1.0990},{1.0990,1.1030,1.0988,1.1025},{1.1025,1.1026,1.0950,1.0955}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ntest>=1 && s.t[0].out==FPLS_HELD && s.t[0].decide==4 && s.t[0].mss_at==-1);
     // without the close back through, the close below the swing low (1.0960) is the shift
     LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0990,1.0970,1.0975},{1.0975,1.0978,1.0960,1.0970},{1.0970,1.0985,1.0965,1.0982},
               {1.0982,1.09995,1.0980,1.0990},{1.0990,1.0992,1.0970,1.0975},{1.0975,1.0976,1.0950,1.0955}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ntest==1 && s.t[0].mss_at==6 && s.t[0].mss_swing==2 && LSNear(s.t[0].mss_level,1.0960));}
    // a gap variety switched off leaves the counts: the sample's M15 gaps without FVGs
    {LSSampleBars();FPLSConfig g=c;static FPLSSlot m;
     long origin=0;for(auto& r:g_bars)if(r.high==1.08500){origin=r.time;break;}
     int n=LSLoad(m,PERIOD_M15,(datetime)(LSSrv(0)-86400),(datetime)(LSSrv(0)+4*86400),(datetime)(LSSrv(0)+4*86400));
     m.o=LSLocate(m.r,n,(datetime)origin);LSBands(m,g,LSPip());LSAnalyse(m,1.085,1.085,LSPip(),g,true);
     int all=m.ngap,fvg=0;for(int q=0;q<m.ngap;q++)if(m.g[q].type==0)fvg++;
     g.gap_mask&=~1;LSAnalyse(m,1.085,1.085,LSPip(),g,true);
     bool none=true;for(int q=0;q<m.ngap;q++)if(m.g[q].type==0)none=false;
     CHECK(all==6 && fvg==3 && m.ngap==3 && none);}
    // gap varieties on hand-made candles: two imbalances either side of one candle (SPB), then an FVG with an imbalance beside it (UFVG)
    {LSMake(s,{{1.0980,1.0990,1.0975,1.0985},{1.0990,1.0998,1.0988,1.0996},{1.1000,1.1004,1.0995,1.1002},{1.1006,1.1012,1.1003,1.1010}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ngap==3 && s.g[0].type==3 && s.g[0].dir==1 && LSNear(s.g[0].lo,1.0985) && LSNear(s.g[0].hi,1.1000));                 // SPB: candles 0 to 2
     CHECK(s.g[1].type==1 && s.g[1].i0==0 && s.g[1].i1==3 && LSNear(s.g[1].lo,1.0990) && LSNear(s.g[1].hi,1.1006));                // UFVG: the FVG 0..2 and the imbalance 2..3
     CHECK(s.g[2].type==0 && s.g[2].i0==1 && LSNear(s.g[2].lo,1.0998) && LSNear(s.g[2].hi,1.1003));                                   // FVG 1..3, no imbalance left
     // an opening gap over the line (and the FVG it leaves)
     LSMake(s,{{1.0980,1.0990,1.0975,1.0985},{1.0985,1.0995,1.0984,1.0994},{1.1005,1.1010,1.1003,1.1008}},c);
     LSAnalyse(s,L,L,LSPip(),c,true);
     CHECK(s.ngap==2 && s.g[0].type==6 && s.g[0].dir==1 && LSNear(s.g[0].lo,1.0994) && LSNear(s.g[0].hi,1.1005) && s.g[1].type==0);}
    // a run ends at a trade-through even when price comes back to the side it started on
    {static FPLSSlot r;r.t.v.clear();r.ntest=4;r.t.v.resize(4);
     int out[]={FPLS_HELD,FPLS_BROKE,FPLS_BROKE,FPLS_HELD},dir[]={-1,1,-1,-1};
     for(int q=0;q<4;q++){LSClearTest(r.t[q]);r.t[q].out=out[q];r.t[q].dir=dir[q];}
     MQLArr<FPLSRun> rv;int n=LSRuns(r,rv);CHECK(n==2 && rv[0].len==1 && rv[0].next==FPLS_BROKE && rv[1].first==3 && rv[1].len==1);}
    // a pip: ten points on 3- and 5-digit symbols, one point otherwise
    {int d0=_Digits;double p0=_Point;_Digits=3;_Point=0.001;CHECK(LSNear(LSPip(),0.01));_Digits=2;_Point=0.01;CHECK(LSNear(LSPip(),0.01));_Digits=d0;_Point=p0;CHECK(LSNear(LSPip(),0.0001));}
    // the candle still forming is not read
    {LSSampleBars();static FPLSSlot f;
     int n=LSLoad(f,PERIOD_M15,(datetime)LSSrv(0),(datetime)LSSrv(1440),(datetime)(LSSrv(930)+600));   // 15:40: the 15:30 candle still forms
     CHECK(n==2 && (long)f.r[n-1].time==LSSrv(915) && f.last==n);
     n=LSLoad(f,PERIOD_M15,(datetime)LSSrv(0),(datetime)LSSrv(1440),(datetime)(LSSrv(930)+900));CHECK(n==3 && (long)f.r[n-1].time==LSSrv(930));}
    // timeframes, sessions, steps, the hold chance and the study's rates
    CHECK(LSTfSeconds(PERIOD_M1)==60 && LSTfSeconds(PERIOD_M15)==900 && LSTfSeconds(PERIOD_M30)==1800 && LSTfSeconds(PERIOD_H1)==3600 && LSTfSeconds(PERIOD_H4)==14400);
    CHECK(LSTfSeconds(PERIOD_D1)==86400 && LSTfSeconds(PERIOD_W1)==604800 && LSTfSeconds(PERIOD_H12)==43200 && LSTfSeconds(PERIOD_M20)==1200);
    CHECK(LSSessionOfMinute(1140)==0 && LSSessionOfMinute(210)==1 && LSSessionOfMinute(510)==2 && LSSessionOfMinute(1050)==0 && LSSessionOfMinute(750)==2 && LSSessionOfMinute(150)==0);
    CHECK(LSNear(LSStepIn(1,1,"1,1.5,2"),1.5) && LSNear(LSStepIn(2,1,"1,1.5,2"),2) && LSNear(LSStepIn(1,-1,"1,1.5,2"),1) && LSNear(LSStepIn(1.4,1,"1,1.5,2"),2));
    CHECK(LSNear(LSHoldChance(0.71,11,13),(5*0.71+11)/18.0) && LSNear(LSHoldChance(0.5,0,0),0.5));
    {ArrayResize(g_lss_total,4*(FPLS_SLOTS+1));ArrayResize(g_lss_held,4*(FPLS_SLOTS+1));
     for(int i=0;i<4*(FPLS_SLOTS+1);i++){g_lss_total[i]=0;g_lss_held[i]=0;}
     g_lss_total[LSStudyIndex(0,1)]=40;g_lss_held[LSStudyIndex(0,1)]=30;g_lss_total[LSStudyIndex(3,1)]=100;g_lss_held[LSStudyIndex(3,1)]=60;
     g_lss_total[LSStudyIndex(2,1)]=10;g_lss_held[LSStudyIndex(2,1)]=10;
     CHECK(LSNear(LSStudyRate(0,1),31.0/42) && LSNear(LSStudyRate(2,1),61.0/102) && LSNear(LSStudyRate(1,-1),0.5));}   // a family with 10 retests: every line's rate
    // ---- settings: their own file for the workspace, checked when read; damaged or out of range is refused
    {FPLSConfig a;LSDefaults(a);a.band_mode=1;a.band_atr=15;a.decide_atr=30;a.swing=3;a.tf_mask=(1<<1)|(1<<4);a.gap_mask=5;a.labels=true;a.marks=false;a.react_pips=15;
     CHECK(LSWriteFile("s1.stats",a));FPLSConfig b;LSDefaults(b);
     CHECK(LSReadFile("s1.stats",b) && b.band_mode==1 && b.band_atr==15 && b.decide_atr==30 && b.swing==3 && b.tf_mask==18 && b.gap_mask==5 && b.labels && !b.marks && LSNear(b.react_pips,15));
     FPLSConfig bad=a;bad.decide_atr=10;CHECK(!LSWriteFile("s2.stats",bad));   // decided inside the band
     bad=a;bad.tf_mask=0;CHECK(!LSWriteFile("s2.stats",bad));
     g_disk["s3.stats"]=g_disk["s1.stats"].substr(0,20);FPLSConfig d;LSDefaults(d);CHECK(!LSReadFile("s3.stats",d) && d.band_mode==0);}
    // ---- 1.72.01: the touch band starts at 0, the default: a candle must reach the line itself
    {FPLSConfig z;LSDefaults(z);
     CHECK(LSNear(z.band_pips,0) && z.band_atr==0 && LSNear(z.decide_pips,2) && z.decide_atr==20 && z.text_pt==10 && LSValidConfig(z));
     // half a pip short is no test without a band (1.72's 1 pip made it a touch)
     LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.09995,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
     LSAnalyse(s,L,L,LSPip(),z,true);CHECK(s.armed==1 && s.ntest==0);
     // reaching the line exactly is a touch: nothing past it, so no stop beyond it either
     LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.1000,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
     LSAnalyse(s,L,L,LSPip(),z,true);
     CHECK(s.ntest==1 && s.t[0].out==FPLS_HELD && s.t[0].dir==-1 && s.t[0].kind==FPLS_TOUCH && s.t[0].start==2 && LSNear(s.t[0].depth,0) && LSNear(s.t[0].risk,0) && LSNear(s.t[0].rmult,0) && LSNear(s.t[0].react,25));
     // any way past it is a sweep
     LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.10005,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
     LSAnalyse(s,L,L,LSPip(),z,true);
     CHECK(s.ntest==1 && s.t[0].kind==FPLS_SWEEP && LSNear(s.t[0].depth,0.5) && LSNear(s.t[0].risk,0.5) && LSNear(s.t[0].rmult,50));
     // ... from above as well: a dip to the line itself, closed back up, is a bullish touch
     LSMake(s,{{1.1010,1.1015,1.1000,1.1012},{1.1012,1.1020,1.1008,1.1015},{1.1015,1.1016,1.1000,1.1010},{1.1010,1.1030,1.1008,1.1028}},z);
     LSAnalyse(s,L,L,LSPip(),z,true);
     CHECK(s.ntest==1 && s.t[0].out==FPLS_HELD && s.t[0].dir==1 && s.t[0].kind==FPLS_TOUCH && LSNear(s.t[0].depth,0));
     // ATR bands from 0 too
     z.band_mode=1;LSMake(s,{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.09995,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
     LSAnalyse(s,L,L,LSPip(),z,true);CHECK(s.ntest==0 && s.band[2]==0 && s.dec[2]>0);}
    // ... and its steps: 0, 0.5, 1 pip (0, 5% of ATR); the decision distance keeps its own, never inside the band
    {FPLSConfig keep=g_lscfg;LSDefaults(g_lscfg);
     CHECK(LSStep("band",-1) && LSNear(g_lscfg.band_pips,0) && LSStep("band",1) && LSNear(g_lscfg.band_pips,0.5) && LSStep("band",1) && LSNear(g_lscfg.band_pips,1) && LSNear(g_lscfg.decide_pips,2));
     CHECK(LSStep("dec",-1) && LSNear(g_lscfg.decide_pips,1.5) && LSStep("dec",-1) && LSNear(g_lscfg.decide_pips,1) && LSStep("dec",-1) && LSNear(g_lscfg.decide_pips,1));
     g_lscfg.band_mode=1;CHECK(LSStep("band",-1) && g_lscfg.band_atr==0 && LSStep("band",1) && g_lscfg.band_atr==5 && g_lscfg.decide_atr==20);
     g_lscfg=keep;}
    // ---- 1.72.01 settings: the text size kept; a 1.72 file (schema 1) is read, its 1-pip (10%) default band
    // moving to 0 (a band chosen is kept) and the text taking its default
    {FPLSConfig a;LSDefaults172(a);a.swing=3;a.labels=true;LSWrite172("old.stats",a);
     FPLSConfig b;LSDefaults(b);b.text_pt=14;
     CHECK(LSReadFile("old.stats",b) && LSNear(b.band_pips,0) && b.band_atr==0 && LSNear(b.decide_pips,2) && b.swing==3 && b.labels && b.text_pt==10);
     a.band_pips=2;a.band_atr=15;a.decide_pips=3;a.decide_atr=30;LSWrite172("old.stats",a);
     CHECK(LSReadFile("old.stats",b) && LSNear(b.band_pips,2) && b.band_atr==15 && LSNear(b.decide_pips,3) && b.decide_atr==30);
     FPLSConfig n;LSDefaults(n);n.text_pt=16;CHECK(LSWriteFile("new.stats",n));
     FPLSConfig m;LSDefaults(m);CHECK(LSReadFile("new.stats",m) && m.text_pt==16 && LSNear(m.band_pips,0) && m.band_atr==0);
     n.text_pt=FPLS_TEXT_MAX+1;CHECK(!LSWriteFile("bad.stats",n));n.text_pt=FPLS_TEXT_MIN-1;CHECK(!LSWriteFile("bad.stats",n));
     n.text_pt=10;n.band_pips=-0.5;CHECK(!LSWriteFile("bad.stats",n));
     n.band_pips=0;n.decide_pips=0;CHECK(!LSWriteFile("bad.stats",n));               // a test has to be decided somewhere
     n.decide_pips=2;n.band_mode=1;n.band_atr=0;n.decide_atr=0;CHECK(!LSWriteFile("bad.stats",n));
     n.decide_atr=5;CHECK(LSWriteFile("bad.stats",n));}
    // ---- the window, from a price point line's buttons: Tuesday's London high (1.1050 at 05:12), H1 chart
    g_chart.clear();
    for(long t=SV(2026,11,17,14,0);t>=SV(2026,11,13,9,0);t-=3600){MqlRates r{};r.time=t;r.open=1.1;r.high=1.1001;r.low=1.0999;r.close=1.1;g_chart.push_back(r);}
    g_fake_visible_bars=40;
    long dtue=FPDaysFromCivil(2026,11,17);
    FPPointConfig pc;FPPDefaults(pc);int lon=FindRow(pc,"London");
    for(int r=0;r<pc.count;r++)pc.rows[r].enabled=r==lon;
    g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);g_xy_t0=SV(2026,11,17,0,0);
    g_pcfg=pc;g_pcfg.days_back=2;g_pcfg.end_taken=false;g_pact=g_pcfg;g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}
    int l=OccOf(lon,dtue),k=-1;CHECK(l>=0);
    for(int q=0;q<g_ppline_n;q++)if(g_ppline[q].occ==l && g_ppline[q].part==0)k=q;
    CHECK(k>=0);
    if(k>=0)
      {
       int x=(g_ppline[k].x0+g_ppline[k].x1)/2,y=g_ppline[k].y;
       g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);CHECK(PPSelValid() && g_psel_part==0);
       g_ui_dirty=true;BuildUI();
       int go=RegFind(UIS("X.Go")),st=RegFind(UIS("X.Stats"));
       CHECK(st>=0 && go>=0 && g_texts[UIS("X.Stats")]=="Stats" && g_reg[st].x>g_reg[go].x && HitPointChip(g_reg[st].x+U(5),g_reg[st].y+U(5)));
       // Stats reads the line on the chart's timeframe: from 05:12 on, two touches from below (12:30 and 13:05), both held
       Click(UIS("X.Stats"));
       CHECK(g_ls_open && !PPSelValid() && g_ls_line.family==0 && g_ls_line.part==0 && LSNear(g_ls_line.lo,1.105) && g_ls_line.origin==SV(2026,11,17,5,12) && g_ls_line.end==0);
       CHECK(g_ls_nslot==4 && g_ls_slot[0].tf==PERIOD_H1 && g_ls_slot[1].tf==PERIOD_M1 && g_ls_slot[2].tf==PERIOD_M15 && g_ls_slot[3].tf==PERIOD_H4);   // M1, M15, H4 picked
       CHECK(g_ls_slot[0].r[g_ls_slot[0].o].time==SV(2026,11,17,5,0) && g_ls_slot[0].ntest==2 && g_ls_slot[0].t[0].out==FPLS_HELD && g_ls_slot[0].t[1].out==FPLS_HELD);
       CHECK(g_ls_slot[0].r[g_ls_slot[0].t[0].start].time==SV(2026,11,17,12,0) && g_ls_slot[0].r[g_ls_slot[0].t[1].start].time==SV(2026,11,17,13,0) && g_ls_slot[0].t[0].dir==-1);
       // the M1 tests inside each, and H4 over them
       CHECK(LSV(0,1)==1 && LSV(1,1)==1 && LSV(0,3)==1 && LSV(1,3)==1 && LSNear(g_ls_w,4) && LSNear(g_ls_hw,4) && g_ls_group==3);
       {FPLSLine q;CHECK(!LSLineOfPoint(l,3,q));                                       // a session's range box is no line
        CHECK(g_pocc[l].tk[0]==SV(2026,11,17,13,5));
        g_pact.end_taken=true;g_pact.taken_end=1;CHECK(LSLineOfPoint(l,0,q) && q.end==SV(2026,11,17,17,0));   // taken at 13:05: to the end of that day
        g_pact.taken_end=4;CHECK(LSLineOfPoint(l,0,q) && q.end==0);                       // kept until the look back drops it: runs on
        g_pact.taken_end=0;CHECK(LSLineOfPoint(l,0,q) && q.end==SV(2026,11,17,13,5));
        g_pocc[l].pend[0]=SV(2026,11,17,13,30);CHECK(LSLineOfPoint(l,0,q) && q.end==SV(2026,11,17,13,30));g_pocc[l].pend[0]=0;
        g_pocc[l].pflags[0]=8;CHECK(LSLineOfPoint(l,0,q) && q.end==0);g_pocc[l].pflags[0]=1;CHECK(LSLineOfPoint(l,0,q) && q.back);g_pocc[l].pflags[0]=0;
        g_pact.end_taken=false;g_pact.taken_end=0;}
       // the window: its buttons, tabs and body canvas; it counts as a window for the pointer
       g_ui_dirty=true;BuildUI();
       CHECK(RegFind(UIS("S.Bg"))>=0 && RegFind(UIS("S.Tab0"))>=0 && RegFind(UIS("S.Tab11"))>=0 && RegFind(UIS("S.Close"))>=0 && RegFind(UIS("S.Rd4"))>=0);
       CHECK(g_texts[UIS("S.Title")].find("Stats: LNH")==0 && g_texts[UIS("S.V_band")]=="1" && g_texts[UIS("S.V_dec")]=="2" && g_ls_body_ready && g_objs.count(Obj("LSBody"))==1);
       CHECK(LSHit(g_panel_x+U(20),g_panel_y+U(20)) && HitUI(g_panel_x+U(20),g_panel_y+U(20)) && !LSHit(g_panel_x+U(g_ls_pw)+5,g_panel_y+U(20)));
       // 1.72.01: 10 pt text, in points like the panel's labels, measures 10/9 of 1.72's 12 px here: the body's
       // layout grows with it (524 -> 582), and the window with it and its scroll bar (540 -> 616), with A- / A+
       // beside the close button
       CHECK(g_lscfg.text_pt==10 && LSNear(g_ls_k,10.0/9) && g_ls_pw==616 && g_ls_font==100 && LSHit(g_panel_x+U(610),g_panel_y+U(20)) && g_ls_bw==U(600) && LSU(524)==582);
       CHECK(RegFind(UIS("S.TxDn"))>=0 && RegFind(UIS("S.TxUp"))>=0 && g_reg[RegFind(UIS("S.Close"))].x==g_panel_x+U(586) && g_reg[RegFind(UIS("S.TxUp"))].x==g_panel_x+U(554));
       {LSFont(false);CHECK(g_body_font==-100);LSFont(true,20);CHECK(g_body_font==-167);}   // tenths of a point: it follows the screen's scaling
       // a tab opens at its top
       {g_ls_scroll=50;LSClick("Tab1");CHECK(g_ls_scroll==0);LSClick("Tab0");}
       // every tab draws; the body says what it counted
       g_body_texts.clear();g_rec_body=true;
       for(int t=0;t<FPLS_TABS;t++)
         {
          LSClick("Tab"+std::to_string(t));CHECK(g_ls_tab==t && g_ls_scroll==0);g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("S.Tab"+std::to_string(t))]==LSTabName(t));
          for(int y=g_ls_bh;y<g_ls_content;y+=g_ls_bh){g_ls_scroll=y;LSDrawBody();}
          g_ls_scroll=0;LSDrawBody();
         }
       g_rec_body=false;
       {bool exact=false;for(auto& x:g_body_texts)if(x=="tests")exact=true;CHECK(exact);}   // the Summary's first figure
       CHECK(BodySaid("tests") && BodySaid("Reached before price came back to the line") && BodySaid("trap rate: of 0 closes through") && BodySaid("Rejections, checked on each higher timeframe"));
       CHECK(BodySaid("Every test, in order") && BodySaid("No flip yet: the line has kept one role.") && BodySaid("Tests by hour, server time") && BodySaid("Study: every line on this chart"));
       {g_zact.clock=1;g_body_texts.clear();g_rec_body=true;LSClick("Tab9");g_ui_dirty=true;BuildUI();
        for(int y=g_ls_bh;y<g_ls_content;y+=g_ls_bh){g_ls_scroll=y;LSDrawBody();}
        g_ls_scroll=0;g_rec_body=false;CHECK(BodySaid("Tests by hour, New York") && !BodySaid("Tests by hour, server time"));
        g_body_texts.clear();g_rec_body=true;LSClick("Tab0");g_ui_dirty=true;BuildUI();g_rec_body=false;
        CHECK(BodySaid(" New York. Read on "));g_zact.clock=0;
        g_body_texts.clear();g_rec_body=true;g_ls_body_dirty=true;LSDrawBody();g_rec_body=false;CHECK(BodySaid(", formed ") && !BodySaid(" New York. Read on "));}
       // Events: a click on an event finds its candle on the chart
       LSClick("Tab11");g_ui_dirty=true;BuildUI();
       CHECK(g_ls_hit_n>=3);
       {int n0=g_nav_calls,row=g_ls_hit_n-1,bar=g_ls_hit_bar[row];
        LSBodyClick(g_ls_bx+10,g_ls_by+(g_ls_hit_y0[row]+g_ls_hit_y1[row])/2-g_ls_scroll);
        CHECK(g_nav_calls==n0+1 && g_ls_hl==bar && !g_autoscroll && g_ls_body_dirty);}
       // the wheel scrolls a body taller than its window, and stops at its end
       {LSClick("Tab4");g_ui_dirty=true;BuildUI();CHECK(g_ls_content>g_ls_bh);
        // 1.72.01: three rows a notch (21 px rows at 10 pt), anywhere over the window, not beside it
        CHECK(LSU(19)==21 && LSWheel(g_ls_bx+5,g_ls_by+5,-120) && g_ls_scroll==63 && LSWheel(g_ls_bx-5,g_ls_by+5,-120) && g_ls_scroll==126);
        CHECK(!LSWheel(g_panel_x+U(g_ls_pw)+5,g_ls_by+5,-120) && g_ls_scroll==126);
        // where the pointer last moved counts when the wheel's own coordinates miss the window
        {bool in=g_mouse_in;int mx=g_mouse_x,my=g_mouse_y;g_mouse_in=true;g_mouse_x=g_ls_bx+20;g_mouse_y=g_ls_by+20;
         CHECK(LSWheel(3000,-40,120) && g_ls_scroll==63);
         g_mouse_x=g_panel_x+U(g_ls_pw)+20;CHECK(!LSWheel(3000,-40,120) && g_ls_scroll==63);
         g_mouse_in=false;g_mouse_x=g_ls_bx+20;CHECK(!LSWheel(3000,-40,120) && g_ls_scroll==63);   // the pointer left the chart: not its last place
         g_mouse_in=in;g_mouse_x=mx;g_mouse_y=my;}
        // a touchpad's part of a notch moves its share
        CHECK(LSWheel(g_ls_bx+5,g_ls_by+5,-40) && g_ls_scroll==84);
        for(int w=0;w<100;w++)LSWheel(g_ls_bx+5,g_ls_by+5,-120);
        CHECK(g_ls_scroll==g_ls_content-g_ls_bh);LSWheel(g_ls_bx+5,g_ls_by+5,1200);CHECK(g_ls_scroll==0);}
       // 1.72.01: the scroll bar beside the body. Presses come from the pointer's moves: an arrow moves a row,
       // the track a page, the thumb drags; arrows and track repeat while held
       {LSDrawBody();
        int bx=g_ls_bx+g_ls_bw-g_ls_sbw/2,top=g_ls_by+g_ls_sbw/2,bot=g_ls_by+g_ls_bh-g_ls_sbw/2,most=g_ls_content-g_ls_bh,row=LSU(19);
        CHECK(g_ls_sbw==U(16) && g_ls_cw==g_ls_bw-U(18) && g_ls_cw==LSU(524) && most>0 && LSBarPart(bx,top)==-1 && LSBarPart(bx,bot)==1 && LSBarPart(g_ls_bx+g_ls_cw-2,top)==0 && LSBarPart(bx,g_ls_by+g_ls_ty+g_ls_th/2)==3);
        HandlePointer(bx,bot,true);CHECK(g_ls_spress==1 && g_ls_scroll==row && g_ls_open);HandlePointer(bx,bot,false);CHECK(g_ls_spress==0 && g_ls_open);
        HandlePointer(bx,top,true);HandlePointer(bx,top,false);CHECK(g_ls_scroll==0);
        HandlePointer(bx,top,true);HandlePointer(bx,top,false);CHECK(g_ls_scroll==0);          // at the top already
        // held: again after 0.4 s, then every 50 ms, while the pointer stays on the arrow
        HandlePointer(bx,bot,true);CHECK(g_ls_scroll==row);
        g_fake_ticks+=300;LSTick(g_fake_ticks);CHECK(g_ls_scroll==row);
        g_fake_ticks+=100;LSTick(g_fake_ticks);CHECK(g_ls_scroll==2*row);
        g_fake_ticks+=50;LSTick(g_fake_ticks);CHECK(g_ls_scroll==3*row);
        g_fake_ticks+=20;LSTick(g_fake_ticks);CHECK(g_ls_scroll==3*row);
        HandlePointer(bx-g_ls_sbw*3,bot,true);g_fake_ticks+=100;LSTick(g_fake_ticks);CHECK(g_ls_scroll==3*row);   // slid off the arrow
        HandlePointer(bx-g_ls_sbw*3,bot,false);g_fake_ticks+=1000;LSTick(g_fake_ticks);CHECK(g_ls_scroll==3*row && g_ls_spress==0);
        // released where only the click reports it (no move up): the repeat stops all the same
        HandlePointer(bx,bot,true);CHECK(g_ls_scroll==4*row);FinishPointer(bx,bot);g_fake_ticks+=500;LSTick(g_fake_ticks);g_fake_ticks+=500;LSTick(g_fake_ticks);
        CHECK(g_ls_scroll==4*row && g_ls_spress==0);g_ls_scroll=3*row;
        // the track: a page (the body less two rows) toward the pointer, again while held until the thumb reaches it
        g_ls_scroll=0;LSDrawBody();int page=g_ls_bh-2*row,py=g_ls_by+g_ls_bh-g_ls_sbw-2;
        HandlePointer(bx,py,true);CHECK(g_ls_spress==2 && g_ls_scroll==std::min(page,most));LSDrawBody();
        for(int r=0;r<40;r++){g_fake_ticks+=60;LSTick(g_fake_ticks);LSDrawBody();}
        CHECK(g_ls_scroll==most || LSBarPart(bx,py)==3);
        HandlePointer(bx,py,false);
        {int s0=g_ls_scroll;CHECK(s0>0 && LSBarPart(bx,g_ls_by+g_ls_sbw+1)==-2);
         HandlePointer(bx,g_ls_by+g_ls_sbw+1,true);HandlePointer(bx,g_ls_by+g_ls_sbw+1,false);CHECK(g_ls_scroll==std::max(0,s0-page));}
        // the thumb: the pointer's move over the track's free room moves the content in proportion, held at the ends
        g_ls_scroll=0;LSDrawBody();int room=g_ls_bh-2*g_ls_sbw-g_ls_th,ty=g_ls_by+g_ls_ty+g_ls_th/2;
        CHECK(room>0);
        HandlePointer(bx,ty,true);CHECK(g_ls_spress==3 && g_ls_scroll==0);
        HandlePointer(bx-40,ty+room/2,true);CHECK(std::abs(g_ls_scroll-(int)std::lround((double)(room/2)*most/room))<=1);   // off the bar sideways: still dragging
        HandlePointer(bx,ty+room*3,true);CHECK(g_ls_scroll==most);
        HandlePointer(bx,ty-room*3,true);CHECK(g_ls_scroll==0);
        HandlePointer(bx,ty+room,false);CHECK(g_ls_spress==0 && g_ls_scroll==0 && g_ls_open);
        // a drag begun part way down starts from there
        g_ls_scroll=2*row;LSDrawBody();ty=g_ls_by+g_ls_ty+g_ls_th/2;
        HandlePointer(bx,ty,true);CHECK(g_ls_spress==3);HandlePointer(bx,ty,true);CHECK(g_ls_scroll==2*row);
        HandlePointer(bx,ty+10,true);CHECK(std::abs(g_ls_scroll-2*row-(int)std::lround(10.0*most/room))<=1);
        HandlePointer(bx,ty+10,false);g_ls_scroll=0;LSDrawBody();
        // a click on the bar with no press before it (as a terminal may send) steps it; after a press, the press acted alone
        g_fake_ticks+=5000;LSBodyClick(bx,bot);CHECK(g_ls_scroll==row);
        g_fake_ticks+=600;HandlePointer(bx,bot,true);HandlePointer(bx,bot,false);LSBodyClick(bx,bot);CHECK(g_ls_scroll==2*row);
        // ... and a click that comes before its press: the press does not step again
        g_fake_ticks+=5000;LSBodyClick(bx,bot);CHECK(g_ls_scroll==3*row);g_fake_ticks+=100;HandlePointer(bx,bot,true);HandlePointer(bx,bot,false);CHECK(g_ls_scroll==3*row);
        g_fake_ticks+=600;HandlePointer(bx,bot,true);HandlePointer(bx,bot,false);CHECK(g_ls_scroll==4*row);
        g_ls_scroll=2*row;
        {int n0=g_nav_calls;LSBodyClick(bx,g_ls_by+g_ls_ty+g_ls_th/2);CHECK(g_nav_calls==n0 && g_ls_scroll==2*row);}   // the thumb finds no candle
        // the thumb sits at the top at the start, and meets the bottom arrow at the end
        g_ls_scroll=0;LSDrawBody();CHECK(g_ls_ty==g_ls_sbw);
        g_ls_scroll=most;LSDrawBody();CHECK(g_ls_ty+g_ls_th==g_ls_bh-g_ls_sbw && LSBarPart(bx,bot-g_ls_sbw)==3 && LSBarPart(bx,g_ls_by+g_ls_ty-1)==-2);
        // all in view: the bar has nothing to do
        {int keep=g_ls_content;g_ls_content=g_ls_bh-5;CHECK(LSBarPart(bx,bot)==0 && LSBarPart(bx,top)==0);g_ls_content=keep;}
        g_ls_scroll=0;LSDrawBody();}
       // 1.72.01: A- / A+ step the text (saved for the workspace); the window grows with it as far as the chart allows
       {LSClick("TxUp");CHECK(g_lscfg.text_pt==11 && LSNear(g_ls_k,11.0/9) && g_ls_pw==674);
        FPLSConfig chk;LSDefaults(chk);CHECK(LSReadFile(g_lsstore,chk) && chk.text_pt==11);
        g_ui_dirty=true;BuildUI();CHECK(g_reg[RegFind(UIS("S.Close"))].x==g_panel_x+U(644) && g_ls_bw==U(658) && LSU(19)==23 && g_ls_cw==LSU(524));
        for(int i=0;i<12;i++)LSClick("TxUp");
        CHECK(g_lscfg.text_pt==20);
        // 20 pt wants 1198 px: this chart (1000) has 982 to its right edge, so the text gives way to fit
        g_ui_dirty=true;BuildUI();CHECK(g_ls_pw==982 && LSNear(g_ls_k,948.0/524) && g_ls_font==163 && g_ls_cw==LSU(524));
        for(int i=0;i<12;i++)LSClick("TxDn");
        CHECK(g_lscfg.text_pt==8);
        g_lscfg.text_pt=10;LSSave();
        // a screen at 150%: the same 10 pt is 1.5 times the pixels, and so is the layout
        g_fake_dpi=144;LSMeasure();CHECK(LSNear(g_ls_k,15.0/9) && g_ls_pw==907);
        g_fake_measure=false;LSMeasure();CHECK(LSNear(g_ls_k,10.0/9) && g_ls_pw==616);   // a terminal that cannot measure: by the size alone
        g_fake_measure=true;g_fake_dpi=96;
        // a chart narrower than the window: it keeps its narrowest, and the text gives way
        {int w=g_width;g_width=500;LSMeasure();CHECK(g_ls_pw==540 && LSNear(g_ls_k,506.0/524) && g_ls_font==87);g_width=w;}
        // the panel's scale (InpUIScale) scales the points as it does the labels'
        {double sc=g_scale;g_scale=1.5;LSMeasure();CHECK(g_ls_font==150 && LSNear(g_ls_k,10.0/9));g_scale=sc;}
        g_ui_dirty=true;BuildUI();CHECK(g_ls_pw==616);}
       // 1.72.01: with no band, a rejection that reached the line and no further has nothing to risk: away / risk
       // leaves it out (1.72 would show 0.0R); half a pip through, 25 pips away is 50R
       {static FPLSSlot keep;keep=g_ls_slot[0];int tab=g_ls_tab;FPLSConfig z;LSDefaults(z);
        LSMake(g_ls_slot[0],{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.1000,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
        LSAnalyse(g_ls_slot[0],1.1,1.1,LSPip(),z,true);
        g_ls_tab=4;g_ls_scroll=0;g_body_texts.clear();g_rec_body=true;LSDrawBody();
        for(int y=g_ls_bh;y<g_ls_content;y+=g_ls_bh){g_ls_scroll=y;LSDrawBody();}
        g_rec_body=false;
        CHECK(g_ls_slot[0].ntest==1 && LSNear(g_ls_slot[0].t[0].risk,0) && BodySaid("away / risk, median") && BodySaid("touch") && !BodySaid("0.0R"));
        LSMake(g_ls_slot[0],{{1.0990,1.1000,1.0985,1.0988},{1.0988,1.0992,1.0980,1.0985},{1.0985,1.10005,1.0984,1.0990},{1.0990,1.0992,1.0975,1.0978}},z);
        LSAnalyse(g_ls_slot[0],1.1,1.1,LSPip(),z,true);
        g_ls_scroll=0;g_body_texts.clear();g_rec_body=true;LSDrawBody();
        for(int y=g_ls_bh;y<g_ls_content;y+=g_ls_bh){g_ls_scroll=y;LSDrawBody();}
        g_rec_body=false;
        {int n50=0;for(auto& x:g_body_texts)if(x=="50.0R")n50++;CHECK(BodySaid("sweep") && n50>=4);}   // the figure, the All and Bearish columns, its row (drawn on each page it shows on)
        g_ls_slot[0]=keep;g_ls_tab=tab;g_ls_scroll=0;g_ls_body_dirty=true;LSDrawBody();}
       // settings: a step up widens the band, saved for the workspace; the decision distance never sits inside the band
       g_disk.erase(g_lsstore);LSClick("Up_band");CHECK(LSNear(g_lscfg.band_pips,1.5) && LSNear(g_lscfg.decide_pips,2) && g_disk.count(g_lsstore)==1);
       LSClick("Up_band");LSClick("Up_band");CHECK(LSNear(g_lscfg.band_pips,3) && LSNear(g_lscfg.decide_pips,3));
       LSClick("Dn_dec");CHECK(LSNear(g_lscfg.decide_pips,3));
       LSClick("Atr");CHECK(g_lscfg.band_mode==1);g_ui_dirty=true;BuildUI();CHECK(g_texts[UIS("S.V_band")]=="10%" && g_texts[UIS("S.U_dec")]=="of ATR(14)");
       LSClick("Pips");g_lscfg.band_pips=1;g_lscfg.decide_pips=2;LSChanged();
       // timeframes picked: never none; reading another timeframe
       {int m=g_lscfg.tf_mask;LSClick("Tf0");LSClick("Tf2");LSClick("Tf5");CHECK(g_lscfg.tf_mask==0 || g_lscfg.tf_mask==(1<<5));CHECK(g_lscfg.tf_mask!=0);g_lscfg.tf_mask=m;LSChanged();}
       LSClick("Rd2");CHECK(LSReadTf()==PERIOD_M15 && g_ls_slot[0].tf==PERIOD_M15 && g_ls_slot[0].ntest==2);
       LSClick("Rd4");CHECK(g_ls_read==PERIOD_CURRENT && LSReadTf()==PERIOD_H1);
       // gap varieties switched off leave every count
       {LSClick("Gap0");CHECK((g_lscfg.gap_mask&1)==0);LSClick("Gap0");CHECK((g_lscfg.gap_mask&1)!=0);}
       // marks on the chart while open: a number at each test; none with marks off
       {g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;int nums=0;for(auto& t:g_texts_out)if(t.t=="1" || t.t=="2")nums++;CHECK(nums>=2);
        LSClick("Marks");CHECK(!g_lscfg.marks);g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;nums=0;for(auto& t:g_texts_out)if(t.t=="1" || t.t=="2")nums++;CHECK(nums==0);
        LSClick("Marks");}
       // another chart of the workspace changes the settings: picked up
       // the timeframe read goes back to the chart's when it closes; hidden with the tool, its body goes too
       {LSClick("Rd2");CHECK(LSReadTf()==PERIOD_M15);LSClose();CHECK(LSReadTf()==PERIOD_H1);
        g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);g_ui_dirty=true;BuildUI();Click(UIS("X.Stats"));g_ui_dirty=true;BuildUI();CHECK(g_ls_open && g_ls_body_ready);
        g_hidden=true;g_ui_dirty=true;BuildUI();CHECK(!g_ls_body_ready && g_objs.count(Obj("LSBody"))==0);g_hidden=false;g_ui_dirty=true;BuildUI();CHECK(g_ls_body_ready);}
       // Esc closes it; so does opening another window
       {OnChartEvent(CHARTEVENT_KEYDOWN,27,0,"");CHECK(!g_ls_open);g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("S.Bg"))<0 && !g_ls_body_ready && g_objs.count(Obj("LSBody"))==0);}
       g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);g_ui_dirty=true;BuildUI();Click(UIS("X.Stats"));CHECK(g_ls_open);
       OpenZones();CHECK(!g_ls_open && g_zeditor);CloseZones();
       // nothing selected: no window
       PPClearSel();LSOpen();CHECK(!g_ls_open && g_status.find("Stats needs a line")==0);
       // not over another window: it waits for it to close
       {g_fake_ticks+=1000;BeginMouse(x,y);EndMouse(x,y);CHECK(PPSelValid());
        g_zeditor=true;LSOpen();CHECK(!g_ls_open && g_status=="Close the Zones window first.");g_zeditor=false;
        g_peditor=true;LSOpen();CHECK(!g_ls_open && g_status=="Close the Price points window first.");g_peditor=false;
        g_reditor=true;LSOpen();CHECK(!g_ls_open && g_status=="Close the Risk window first.");g_reditor=false;PPClearSel();}
      }
    // ---- the study: every line on the chart, and the hold chance on line labels
    {g_fake_ticks+=1000;BeginMouse(0,0);EndMouse(0,0);
     g_lscfg.labels=true;g_lss_key=0;g_lss_done=false;g_lss_busy=false;
     for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
     CHECK(g_lss_done && g_lsq_n>=2 && g_lss_lines==g_lsq_n && g_lss_n>=2 && g_lss_tf[0]==PERIOD_H1);
     int o2=OccOf(lon,dtue);
     string ch=LSLabelChance(0,g_pocc[o2].uid,g_pocc[o2].key,0);
     CHECK(StringLen(ch)>=3 && ch.back()=='%');
     // the label of London's high carries it
     g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
     bool lab=false;for(auto& t:g_texts_out)if(t.t.find("LNH")==0 && t.t.find(ch)!=string::npos)lab=true;
     CHECK(lab);
     g_lscfg.labels=false;CHECK(LSLabelChance(0,g_pocc[o2].uid,g_pocc[o2].key,0)=="");
     // 1.72.02: its hover info has it whether or not the labels do (the study runs for hover info alone); a
     // session's range box is no line, so it has none
     {MQLArr<string> tl;color ac=clrNONE;PPTip(o2,0,tl,ac);
      CHECK(!g_ls_open && LSStudyWanted() && TipHas(tl,"Hold\t"+ch.substr(1)+" next test"));
      PPTip(o2,3,tl,ac);CHECK(tl.v.size()>2 && !TipStarts(tl,"Hold"));
      bool f=InpHoverFibInfo,z=g_zact.enabled;InpHoverFibInfo=false;g_zact.enabled=false;
      CHECK(g_pact.enabled && g_pact.hover && LSStudyWanted());g_pact.hover=false;CHECK(!LSStudyWanted());   // no hover info, no labels, no window: no study
      g_pact.hover=true;InpHoverFibInfo=f;g_zact.enabled=z;}
     // an opening range gap (ORG) row: its zone once, whatever lines it draws
     {int org=FindRow(g_pact,"ORG");g_pact.rows[org].enabled=true;g_pocc_dirty=true;for(int f=0;f<40;f++){g_dirty=true;Render();}
      MQLArr<FPLSLine> q;int n=LSGather(q),zones=0,org_lines=0,occs=0;
      for(int i=0;i<n;i++)if(q[i].uid==g_pact.rows[org].uid){org_lines++;if(q[i].part==3)zones++;}
      for(int i=0;i<g_pocc_n;i++)if(g_pocc[i].row==org && g_pocc[i].state==1)occs++;
      CHECK(occs>=1 && org_lines==occs && zones==occs && (g_pact.rows[org].parts&~FPPP_BOX)!=0);   // one zone per occurrence, not one per line
      g_pact.rows[org].enabled=false;g_pocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}}
     // settings that change what the study reads start it over
     ulong key=g_lss_key;g_lscfg.band_pips=2;g_lscfg.decide_pips=2;CHECK(LSStudyKey()!=key && !LSStudyReady());g_lscfg.band_pips=1;CHECK(LSStudyReady());}
    // ---- a Fib level: read from the drawing's later anchor; rayed right it runs on
    {g_count=1;MakeFib(g_sets[0],779,"Stats fib",false,PERIOD_M5);
     g_sets[0].ta=SV(2026,11,17,9,0);g_sets[0].tb=SV(2026,11,17,7,0);g_sets[0].pa=1.1050;g_sets[0].pb=1.0950;g_sets[0].left=g_sets[0].tb;g_sets[0].right=SV(2026,11,17,13,0);
     g_dirty=true;Render();CHECK(g_geo[0].valid);
     int ky=g_geo[0].ly[1],kx=(g_geo[0].xl+g_geo[0].xr)/2;
     g_fake_ticks+=1000;BeginMouse(kx,ky);EndMouse(kx,ky);CHECK(g_selected==0 && FLSelValid());
     g_ui_dirty=true;BuildUI();CHECK(RegFind(UIS("X.Stats"))>=0);
     Click(UIS("X.Stats"));
     CHECK(g_ls_open && g_ls_line.family==2 && g_ls_line.part==1 && LSNear(g_ls_line.lo,1.1) && g_ls_line.origin==SV(2026,11,17,9,0) && g_ls_line.end==SV(2026,11,17,13,0));
     CHECK(g_texts[UIS("S.Title")].find("Stats: Stats fib 50%")==0 || g_ls_line.name=="Stats fib 50%");
     LSClose();
     g_sets[0].ray_right=true;FPLSLine L;CHECK(LSLineOfFib(0,1,L) && L.end==0);g_sets[0].ray_right=false;
     // 1.72.02: the hover info of its 50% level has that level's chance (the labels off)
     {g_lscfg.labels=false;g_lss_key=0;g_lss_done=false;g_lss_busy=false;
      for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
      g_lscfg.labels=true;string fch=LSLabelChance(2,779,(long)MathRound(g_sets[0].levels[1].value*1000000),1);g_lscfg.labels=false;
      MQLArr<string> tl;color ac=clrNONE;FibTip(g_sets[0],1,tl,ac);
      CHECK(g_lss_done && StringLen(fch)>=3 && TipHas(tl,"Hold\t"+fch.substr(1)+" next test"));}
     {g_selected=0;g_fsel_uid=779;g_fsel_level=1;LSOpen();
      CHECK(g_ls_open && g_ls_slot[0].last>0 && g_ls_slot[0].r[g_ls_slot[0].last-1].time<SV(2026,11,17,13,0) && g_ls_slot[0].r[g_ls_slot[0].last-1].time==SV(2026,11,17,12,0));
      g_sets[0].ray_left=true;LSCompute();CHECK(g_ls_line.back && g_ls_slot[0].o==0 && g_ls_slot[0].r[0].time<SV(2026,11,17,9,0));
      g_sets[0].ray_left=false;LSClose();}
     g_count=0;g_selected=-1;PPClearSel();}
    // ---- a zone line: read from the candle that made the zone's high
    {g_pact.enabled=false;g_pcfg.enabled=false;g_pocc_n=0;FPZoneConfig zc;FPZoneDefaults(zc,false);int lz=FindZone(zc,"London KZ");
     for(int q=0;q<zc.count;q++)zc.zones[q].enabled=q==lz;
     zc.zones[lz].box=true;zc.zones[lz].ends=3;zc.zones[lz].open_line=0;
     g_zcfg=zc;g_zact=zc;g_zact.broker_mode=1;g_zact.days_back=2;ZoneResolveBroker();
     g_test_now=SV(2026,11,17,14,0);PPMakeBars(g_test_now);PPSetBar(2026,11,17,3,30,1.1,1.1020,1.0999,1.1);
     g_xy_t0=SV(2026,11,17,0,0);
     g_zocc_dirty=true;for(int f=0;f<10;f++){g_dirty=true;Render();}
     int v=-1;for(int q=0;q<g_zvis_n;q++){int oc=g_zvis[q].occ;if(g_zocc[oc].zone==lz && g_zocc[oc].day==(int)dtue)v=q;}
     CHECK(v>=0);
     if(v>=0)
       {
        int oc=g_zvis[v].occ,x0=g_zvis[v].x0,yh=g_zvis[v].yh;
        g_fake_ticks+=1000;BeginMouse(x0+50,yh);EndMouse(x0+50,yh);CHECK(ZLSelValid() && g_zsel_part==0);
        g_ui_dirty=true;BuildUI();Click(UIS("X.Stats"));
        CHECK(g_ls_open && g_ls_line.family==1 && g_ls_line.extreme==1 && LSNear(g_ls_line.lo,g_zocc[oc].hi) && g_ls_line.end==ZoneWeekEnd(oc));
        CHECK(g_ls_nslot>0 && g_ls_slot[0].r[g_ls_slot[0].o].time==SV(2026,11,17,3,0));   // the H1 candle of 03:30, the zone's high
        {FPLSLine q;g_zact.zones[lz].open_line=1;CHECK(LSLineOfZone(oc,3,q) && q.end==g_zocc[oc].te && q.extreme==0 && LSNear(q.lo,g_zocc[oc].op));
         g_zact.zones[lz].open_line=2;CHECK(LSLineOfZone(oc,3,q) && q.end==ZoneDayEnd(oc));g_zact.zones[lz].open_line=0;CHECK(!LSLineOfZone(oc,3,q));}
        LSClose();
        // 1.72.02: its hover info has its hold chance, as its label would (the labels off: hover info alone runs the study)
        {g_lscfg.labels=false;g_lss_key=0;g_lss_done=false;g_lss_busy=false;
         for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
         g_lscfg.labels=true;string zch=LSLabelChance(1,g_zact.zones[lz].uid,(long)g_zocc[oc].day,0);g_lscfg.labels=false;
         MQLArr<string> tl;color ac=clrNONE;ZoneTip(oc,1,tl,ac);
         CHECK(g_lss_done && StringLen(zch)>=3 && TipHas(tl,"Hold\t"+zch.substr(1)+" next test") && tl.v[3]=="Hold\t"+zch.substr(1)+" next test");
         bool f=InpHoverFibInfo;InpHoverFibInfo=false;CHECK(!g_pact.enabled && g_zact.hover && LSStudyWanted());
         g_zact.hover=false;CHECK(!LSStudyWanted());g_zact.hover=true;InpHoverFibInfo=f;}
       }
     g_zact.enabled=false;g_zcfg.enabled=false;g_zocc_n=0;}
    // ---- the study's arithmetic on the prototype's sample: the HOD Mon line (1.08500) as a line drawn, M15 chart.
    // Before each retest, the highest timeframe whose rejection had closed: #1 none (held); #2, #3, #5, #6, #7 H4 (held),
    // #4 H4 (broke). Its own record: each test once plus once for H4 agreeing (all but #3): 11 of 13.
    {int was=_Period;_Period=PERIOD_M15;g_tf=TFIndex(PERIOD_M15);
     LSSampleBars();g_test_now=(datetime)LSSrv(4*1440);g_chart.clear();g_first_bar=0;
     g_pact.enabled=false;g_zact.enabled=false;g_count=1;MakeFib(g_sets[0],780,"HOD Mon",true,PERIOD_M15);
     long origin=0;for(auto& r:g_bars)if(r.high==1.08500){origin=r.time;break;}
     g_sets[0].pa=1.085;g_sets[0].pb=1.085;g_sets[0].left=(datetime)origin;g_sets[0].right=g_test_now;g_sets[0].ray_right=true;g_sets[0].count=1;g_sets[0].levels[0].value=0;
     LSDefaults172(g_lscfg);g_lscfg.labels=true;g_ls_read=PERIOD_CURRENT;g_lss_key=0;g_lss_done=false;g_lss_busy=false;
     // 1.72.02: until the study's first reading ends, the level's hover info says its chance is coming
     {CHECK(LSStudyStart(ZoneNow()) && g_lss_busy && !LSStudyReady());MQLArr<string> tl;color ac=clrNONE;FibTip(g_sets[0],0,tl,ac);
      CHECK(TipHas(tl,"Hold\tstudy still reading") && LSTipHold(LSKeyOf(2,781,0,0))=="");   // ... for the lines it reads
      g_lscfg.labels=false;CHECK(!g_ls_open && LSStudyWanted());InpHoverFibInfo=false;CHECK(!LSStudyWanted());InpHoverFibInfo=true;g_lscfg.labels=true;}
     g_hover_pending=false;
     for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
     CHECK(g_hover_pending);   // a hover info showing a line asks for its chance again
     CHECK(g_lss_done && g_lsq_n==1 && g_lss_n==2 && g_lss_tf[0]==PERIOD_M15 && g_lss_tf[1]==PERIOD_H4);
     CHECK(g_lss_total[LSStudyIndex(2,FPLS_SLOTS)]==1 && g_lss_held[LSStudyIndex(2,FPLS_SLOTS)]==1 && g_lss_total[LSStudyIndex(2,1)]==6 && g_lss_held[LSStudyIndex(2,1)]==5);
     CHECK(g_lss_total[LSStudyIndex(2,0)]==0 && g_lss_total[LSStudyIndex(3,1)]==6 && g_lss_total[LSStudyIndex(0,1)]==0);
     ulong key=LSKeyOf(2,780,0,0);int j=LSHashFind(key,false);
     CHECK(j>=0 && LSNear(g_lsh_hw[j],11) && LSNear(g_lsh_w[j],13) && g_lsh_group[j]==1 && g_lsh_family[j]==2);
     double want=(5*(6.0/8)+11)/18;
     CHECK(LSNear(LSChanceOfKey(key),want) && LSLabelChance(2,780,0,0)==" 82%");
     {MQLArr<string> tl;color ac=clrNONE;FibTip(g_sets[0],0,tl,ac);CHECK(tl.v.size()>3 && tl.v[2].rfind("Price\t",0)==0 && tl.v[3]=="Hold\t82% next test");   // after its price
      g_sets[0].description="d";g_sets[0].levels[0].description="x";g_sets[0].used=true;FibTip(g_sets[0],0,tl,ac);   // every line it can have
      CHECK(tl.v.size()==8 && tl.v[5]=="Hold\t82% next test" && tl.v[7]=="Status\tUsed");
      g_sets[0].description="";g_sets[0].levels[0].description=FP_DEFAULT_TEXT;g_sets[0].used=false;}
     // a refresh with the same settings keeps the chances on the labels while it reads, then serves its own
     {CHECK(LSStudyStart(ZoneNow()) && g_lss_busy && LSStudyReady() && LSLabelChance(2,780,0,0)==" 82%" && g_lss_total[LSStudyIndex(2,1)]==6);
      for(int f=0;f<30 && g_lss_busy;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
      CHECK(g_lss_done && !g_lss_busy && LSLabelChance(2,780,0,0)==" 82%" && g_lss_total[LSStudyIndex(2,1)]==6 && g_lss_lines==1);}
     // without H4 to check against, the line's own earlier rejections group its retests: #1 none, #2 to #7 by M15
     {int m=g_lscfg.tf_mask;g_lscfg.tf_mask=1;g_lss_done=false;for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}
      CHECK(g_lss_done && g_lss_n==1 && g_lss_total[LSStudyIndex(2,FPLS_SLOTS)]==1 && g_lss_total[LSStudyIndex(2,0)]==6 && g_lss_held[LSStudyIndex(2,0)]==5);
      g_lscfg.tf_mask=m;g_lss_done=false;for(int f=0;f<30 && !g_lss_done;f++){g_fake_ticks+=400;LSStudyTick(g_fake_ticks);}CHECK(g_lss_done && g_lss_n==2);}
     // the window on the same line, read on the chart's M15: the same record, and the same chance
     g_selected=0;g_fsel_uid=780;g_fsel_level=0;g_editor=false;g_drag=0;
     LSOpen();
     double rate=0;bool ready=false;double p=LSWindowChance(rate,ready);
     CHECK(g_ls_open && ready && LSNear(rate,0.75) && LSNear(g_ls_hw,11) && LSNear(g_ls_w,13) && LSNear(p,want) && g_ls_slot[0].ntest==7);
     CHECK(g_ls_nslot==3 && g_ls_slot[1].tf==PERIOD_M1 && g_ls_slot[2].tf==PERIOD_H4 && LSV(2,2)==-1 && LSV(0,2)==1 && LSV(1,1)==-1);   // H4 negates #3; M1 shows only breaks inside #2
     // marks: the numbers of the bullish rejections (#5 to #7) under them, the bearish ones (#1 to #3) above
     {int bull=0,bear=0;
      g_xy_t0=LSSrv(900);g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;          // Monday 15:00 at x 0: #1 to #3 in view
      for(auto& t:g_texts_out)if(t.t=="1" || t.t=="2" || t.t=="3")bear++;
      g_xy_t0=LSSrv(2100);g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;         // Tuesday 11:00 at x 0: #5 to #7
      for(auto& t:g_texts_out)if(t.t=="5" || t.t=="6" || t.t=="7")bull++;
      CHECK(bull>=3 && bear>=3);}
     // the Fib label carries it
     g_texts_out.clear();g_rec=true;g_dirty=true;Render();g_rec=false;
     bool lab=false;for(auto& t:g_texts_out)if(t.t.find(" 82%")!=string::npos)lab=true;
     CHECK(lab);
     LSClose();g_count=0;g_selected=-1;g_fsel_uid=0;g_fsel_level=-1;g_lscfg.labels=false;_Period=was;g_tf=TFIndex(PERIOD_H1);}
    // ---- Share: the Stats settings are a part of the shared file of their own
    {FPLSConfig a;LSDefaults(a);a.swing=4;g_lscfg=a;CHECK(LSSave());
     MQLArr<string> names,files;
     int n=FPSGather(names,files);bool has=false;for(int i=0;i<n;i++)if(names[i]=="stats" && files[i]==g_lsstore)has=true;
     CHECK(has && FPSPartName("stats")=="Stats" && FPSPartsText(false,false,false,false,0,true)=="Stats");
     CHECK(FPSExport()>0);g_lscfg.swing=1;LSSave();
     g_share_parts=FPS_STATS;CHECK(FPSImport() && g_lscfg.swing==4 && g_share_msg.find("Imported Stats.")==0);
     g_share_parts=31;LSDefaults172(g_lscfg);}
    g_chart.clear();g_fake_visible_bars=0;g_autoscroll=true;g_pact.enabled=false;g_pcfg.enabled=false;g_pocc_n=0;g_tf_real=false;
   }

   // ==== 1.72.02: a day's and a week's profile in the candle hover info, on D1 and W1 charts. A broker on New York
   // + 7 h: each daily candle runs 17:00 to 17:00 New York.
   {
    int was=_Period;std::vector<MqlRates> keep_bars=g_bars;FPZoneConfig keep_zones=g_zact;
    FPZoneDefaults(g_zact,false);   // the Sessions zones as they start: Asian 19:00-04:00, London 03:00-12:00, New York 08:00-17:00
    g_tf_real=true;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();g_m1_from=0;g_m5_from=0;g_ct_day=0;
    string ar=" "+Glyph(0x2192)+" ",sp=" "+Glyph(0x203A)+" ",dt=" "+Glyph(0xB7)+" ";
    MQLArr<int> ss,se;FPSessionTimes(ss,se);FPZoneConfig edited;
    CHECK(ss[0]==1140 && se[0]==240 && ss[1]==180 && se[1]==720 && ss[2]==480 && se[2]==1020);
    // the parts of a trading day (New York time; 1 Asia, 2 London, 4 New York): Asia from the open, Asia and London
    // 03:00-04:00, London, London and New York 08:00-12:00, New York to the close; 17:00-19:00 is Asia at a day's
    // start and New York at its end
    {datetime op=SV(2026,11,23,17,0);
     int at[][3]={{2,59,1},{3,0,3},{3,59,3},{4,0,2},{7,59,2},{8,0,6},{11,59,6},{12,0,4},{16,59,4}};
     for(auto& q:at)CHECK(CTPart(SV(2026,11,24,q[0],q[1]),op,ss,se)==q[2]);
     CHECK(CTPart(SV(2026,11,23,17,0),op,ss,se)==1 && CTPart(SV(2026,11,23,17,30),op,ss,se)==1 && CTPart(SV(2026,11,23,18,59),op,ss,se)==1 && CTPart(SV(2026,11,23,19,0),op,ss,se)==1 && CTPart(SV(2026,11,23,23,59),op,ss,se)==1 && CTPart(SV(2026,11,24,0,0),op,ss,se)==1);
     CHECK(CTPart(SV(2026,11,24,17,30),SV(2026,11,23,19,0),ss,se)==4 && CTPart(SV(2026,11,24,18,59),SV(2026,11,23,19,0),ss,se)==4);   // a day opening at 19:00 (a broker on GMT): its end is New York's
     datetime t9=SV(2026,11,24,9,0);
     CHECK(CTPartName(1,t9,ss)=="Asia" && CTPartName(2,t9,ss)=="Ldn" && CTPartName(4,t9,ss)=="NY");
     CHECK(CTPartName(3,SV(2026,11,24,3,30),ss)=="As/Ldn" && CTPartName(6,t9,ss)=="Ldn/NY");
     // 1.72.04: two at once in the order they opened: New York 08:00-20:00 still running when Asia opens at 19:00
     // reads NY/As; New York 02:00-08:00 opening during Asia reads As/NY
     {MQLArr<int> s2,e2;FPSessionTimes(s2,e2);s2[2]=480;e2[2]=1200;
      CHECK(CTPart(SV(2026,11,23,19,30),op,s2,e2)==5 && CTPartName(5,SV(2026,11,23,19,30),s2)=="NY/As");
      s2[2]=120;e2[2]=480;CHECK(CTPart(SV(2026,11,24,3,0),op,s2,e2)==7 && CTPartName(5,SV(2026,11,24,2,30),s2)=="As/NY" && CTPartName(7,SV(2026,11,24,3,0),s2)=="As/NY/Ldn");}
     CHECK(CTClock(SV(2026,11,24,5,12))=="12:12");}   // the broker's server time
    // 1.72.03: the sessions are the Sessions zones' times, on or off: by name (Asian or Asia, London, New York or NY),
    // in the Sessions group only; a session without its zone keeps its own times
    {CHECK(FPSessionOfName("Asian")==0 && FPSessionOfName("  asia ")==0 && FPSessionOfName("LONDON")==1 && FPSessionOfName("New York Session")==2 && FPSessionOfName("NY")==2);
     CHECK(FPSessionOfName("Asian Session")==0 && FPSessionOfName("asia session")==0 && FPSessionOfName("London session")==1 && FPSessionOfName("New York")==2 && FPSessionOfName("NY Session")==2);
     CHECK(FPSessionOfName("London AM")==-1 && FPSessionOfName("New York PM")==-1 && FPSessionOfName("Asian KZ")==-1);
     int as=FindZone(g_zact,"Asian"),lo=FindZone(g_zact,"London"),ny=FindZone(g_zact,"New York"),kz=FindZone(g_zact,"London KZ");
     CHECK(as>=0 && lo>=0 && ny>=0 && kz>=0 && g_zact.zones[lo].group==0 && g_zact.zones[kz].group==1);
     // London 02:00-05:00 and New York 07:00-10:00, both switched off, and the zones off altogether
     g_zact.zones[lo].start=120;g_zact.zones[lo].end=300;g_zact.zones[lo].enabled=false;
     g_zact.zones[ny].start=420;g_zact.zones[ny].end=600;g_zact.zones[ny].enabled=false;g_zact.enabled=false;g_zact.group_on[0]=false;
     g_zact.zones[kz].name="London";g_zact.zones[kz].start=0;g_zact.zones[kz].end=60;   // a killzone named London: not a session
     MQLArr<int> s,e;FPSessionTimes(s,e);
     CHECK(s[0]==1140 && e[0]==240 && s[1]==120 && e[1]==300 && s[2]==420 && e[2]==600);
     datetime op=SV(2026,11,23,17,0);
     CHECK(CTPart(SV(2026,11,24,1,59),op,s,e)==1 && CTPart(SV(2026,11,24,2,0),op,s,e)==3 && CTPart(SV(2026,11,24,4,0),op,s,e)==2);
     CHECK(CTPart(SV(2026,11,24,6,0),op,s,e)==2 && CTPart(SV(2026,11,24,7,0),op,s,e)==4 && CTPart(SV(2026,11,24,12,0),op,s,e)==4);   // between sessions: the last to open
     // Stats: 02:30 is London now (it opened last and runs; 1.72's times made it Asia); between sessions, the last to
     // open since 17:00: 06:30 London, 11:40 New York; 17:30 still Asia, the next to open
     CHECK(LSSessionOfMinute(150)==1 && LSSessionOfMinute(390)==1 && LSSessionOfMinute(700)==2 && LSSessionOfMinute(1050)==0 && LSSessionOfMinute(1200)==0);
     // a session whose zone is renamed keeps its own times
     g_zact.zones[ny].name="NYC";FPSessionTimes(s,e);CHECK(s[2]==480 && e[2]==1020 && s[1]==120);
     g_zact.zones[ny].name="New York";
     g_zact.zones[as].name="Tokyo";FPSessionTimes(s,e);CHECK(s[0]==1140 && e[0]==240);g_zact.zones[as].name="Asian";
     // two running: the one that opened last, whatever the order (New York 01:00-05:00 and London 02:00-06:00: London)
     {int ns=g_zact.zones[ny].start,ne=g_zact.zones[ny].end,ls=g_zact.zones[lo].start,le=g_zact.zones[lo].end;
      g_zact.zones[ny].start=60;g_zact.zones[ny].end=300;g_zact.zones[lo].start=120;g_zact.zones[lo].end=360;
      CHECK(LSSessionOfMinute(180)==1 && LSSessionOfMinute(90)==2);
      g_zact.zones[ny].start=ns;g_zact.zones[ny].end=ne;g_zact.zones[lo].start=ls;g_zact.zones[lo].end=le;}
     // the first Sessions zone of a name counts (London AM renamed London, after it: not)
     int am=FindZone(g_zact,"London AM");CHECK(am>lo && g_zact.zones[am].group==0);
     g_zact.zones[am].name="London";FPSessionTimes(s,e);CHECK(s[1]==120 && e[1]==300);g_zact.zones[am].name="London AM";
     // with London's session renamed, the killzone named London still isn't it: London keeps its own times
     g_zact.zones[lo].name="London X";FPSessionTimes(s,e);CHECK(s[1]==180 && e[1]==720);g_zact.zones[lo].name="London";
     // a session set to one time (start = end) is never open: 09:00 is London's alone
     {MQLArr<int> s2,e2;FPSessionTimes(s2,e2);s2[0]=1140;e2[0]=240;s2[1]=180;e2[1]=720;s2[2]=480;e2[2]=480;
      CHECK(CTPart(SV(2026,11,24,9,0),op,s2,e2)==2 && !FPSessionOpen(480,480,480) && FPSessionOpen(480,480,1020) && FPSessionOpen(100,1140,240) && !FPSessionOpen(240,1140,240));}
     edited=g_zact;
     FPZoneDefaults(g_zact,false);g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();CHECK(LSSessionOfMinute(150)==0);}
    // a week of minutes, Sunday 18:00 to Friday 17:00 New York, flat at 1.1 (high 1.1001, low 1.0999)
    auto Week=[&](){g_bars.clear();
      for(long ny=NY(2026,11,22,18,0);ny<NY(2026,11,27,17,0);ny+=60)
        {long day=FPFloorDiv(ny,86400);int mins=(int)((ny-day*86400)/60);if(mins>=1020 && mins<1080)continue;
         MqlRates r{};r.time=(datetime)FPNYToServer(ny,1,2);r.open=1.1;r.close=1.1;r.high=1.1001;r.low=1.0999;g_bars.push_back(r);}};
    auto Chart=[&](){MQLArr<MqlRates> d;CopyRates(_Symbol,PERIOD_D1,(datetime)0,(datetime)4000000000LL,d);g_chart.assign(d.v.rbegin(),d.v.rend());};
    auto Tip=[&](int shift){MQLArr<string> tl;color ac=clrNONE;CandleTip(shift,tl,ac);return tl.v;};
    Week();
    PPSetBar(2026,11,23,20,0,1.1,1.1010,1.0999,1.1);     // Tuesday: Asia's high
    PPSetBar(2026,11,23,22,0,1.1,1.1001,1.0990,1.1);     // ... and low
    PPSetBar(2026,11,24,5,12,1.1,1.1001,1.0970,1.1);     // London takes the low: the low of the day
    PPSetBar(2026,11,24,10,15,1.1,1.1050,1.0999,1.1);    // London and New York take the high: the high of the day
    PPSetBar(2026,11,24,21,0,1.1,1.1040,1.0999,1.1);     // Wednesday: the high in Asia
    PPSetBar(2026,11,25,14,0,1.1,1.1001,1.0950,1.1);     // ... the low in New York, and lower still
    PPSetBar(2026,11,25,15,0,1.1,1.1001,1.0945,1.1);
    PPSetBar(2026,11,27,13,0,1.1,1.1030,1.0999,1.1);     // Friday: New York takes the high, then the low
    PPSetBar(2026,11,27,15,0,1.1,1.1001,1.0980,1.1);
    _Period=PERIOD_D1;g_tf=TFIndex(PERIOD_D1);Chart();
    CHECK(g_chart.size()==5 && g_chart[3].time==SV(2026,11,23,17,0) && LSNear(g_chart[3].high,1.1050) && LSNear(g_chart[3].low,1.0970));
    {auto t=Tip(3);
     CHECK(t.size()==9 && t[0]=="Tue "+TimeToString(g_chart[3].time,TIME_DATE) && t[1]=="EURUSD  D1" && t[6].rfind("Range\t",0)==0);
     CHECK(t[7]=="Profile\tLdn LOD 12:12"+ar+"Ldn/NY HOD 17:15" && t[8]=="Path\tAsia"+sp+"Ldn LL"+sp+"Ldn/NY HH");}
    {auto t=Tip(2);CHECK(t[0].rfind("Wed ",0)==0 && t[7]=="Profile\tAsia HOD 04:00"+ar+"NY LOD 22:00" && t[8]=="Path\tAsia"+sp+"NY LL");
     g_zact.clock=1;t=Tip(2);CHECK(t[7]=="Profile\tAsia HOD 21:00"+ar+"NY LOD 15:00");g_zact.clock=0;}   // 1.72.05: New York time when chosen, at once
    {auto t=Tip(0);CHECK(t[0].rfind("Fri ",0)==0 && t[7]=="Profile\tNY HOD 20:00"+ar+"NY LOD 22:00" && t[8]=="Path\tAsia"+sp+"NY HH LL");}
    {auto t=Tip(1);CHECK(t[7]=="Profile\tAsia HOD+LOD 01:00" && t[8]=="Path\tAsia");}   // Thursday: flat, both at its first minute
    // the low in the Asia and London overlap (worked out again at once: the day's low moved)
    Tip(3);PPSetBar(2026,11,24,3,30,1.1,1.1001,1.0960,1.1);Chart();
    {auto t=Tip(3);CHECK(t[7]=="Profile\tAs/Ldn LOD 10:30"+ar+"Ldn/NY HOD 17:15" && t[8]=="Path\tAsia"+sp+"As/Ldn LL"+sp+"Ldn/NY HH");}
    PPSetBar(2026,11,24,3,30,1.1,1.1001,1.0999,1.1);Chart();
    // one candle takes both: the low first when it closed up, the high first when it closed down
    PPSetBar(2026,11,23,6,0,1.0980,1.1030,1.0970,1.1020);Chart();
    {auto t=Tip(4);CHECK(t[0].rfind("Mon ",0)==0 && t[7]=="Profile\tLdn HOD+LOD 13:00" && t[8]=="Path\tAsia"+sp+"Ldn LL HH");}
    PPSetBar(2026,11,23,6,0,1.1020,1.1030,1.0970,1.0980);Chart();
    {auto t=Tip(4);CHECK(t[8]=="Path\tAsia"+sp+"Ldn LL HH");}   // the same day's high and low: kept for a second
    g_fake_ticks+=1000;
    {auto t=Tip(4);CHECK(t[8]=="Path\tAsia"+sp+"Ldn HH LL");}
    // no minutes that far back: 5-minute candles (the same times); nor those: 15-minute ones, and it says so
    g_m1_from=SV(2026,11,25,17,0);g_ct_day=0;
    {auto t=Tip(3);CHECK(t[7]=="Profile\tLdn LOD 12:10"+ar+"Ldn/NY HOD 17:15" && t[8]=="Path\tAsia"+sp+"Ldn LL"+sp+"Ldn/NY HH");}
    g_m5_from=SV(2026,11,25,17,0);g_ct_day=0;
    {auto t=Tip(3);CHECK(t[7]=="Profile\tLdn LOD 12:00"+ar+"Ldn/NY HOD 17:15" && t[8]=="Path\tAsia"+sp+"Ldn LL"+sp+"Ldn/NY HH  (M15)");}
    g_m1_from=0;g_m5_from=0;
    // candles that don't make the day's high and low (even by a few points): no profile
    {g_chart[3].high=1.2;auto t=Tip(3);CHECK(t.size()==8 && t[7]=="Profile\tno intraday candles");
     g_chart[3].high=1.1050+5*_Point;t=Tip(3);CHECK(t.size()==8 && t[7]=="Profile\tno intraday candles");
     g_chart[3].high=1.1050+2*_Point;t=Tip(3);CHECK(t.size()==9 && t[7]=="Profile\tLdn LOD 12:12"+ar+"Ldn/NY HOD 17:15");Chart();}
    // 1.72.03: with London 02:00-05:00 and New York 07:00-10:00 in the Zones window, Tuesday's low formed after London
    // closed (London's, the last to open) and its high after New York closed (New York's)
    {Tip(3);g_zact=edited;g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();   // worked out again at once: the times changed
     auto t=Tip(3);CHECK(t[7]=="Profile\tLdn LOD 12:12"+ar+"NY HOD 17:15" && t[8]=="Path\tAsia"+sp+"Ldn LL"+sp+"NY HH");
     FPZoneDefaults(g_zact,false);g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
     t=Tip(3);CHECK(t[7]=="Profile\tLdn LOD 12:12"+ar+"Ldn/NY HOD 17:15");}
    // 1.72.04: New York 08:00-20:00 in the Zones window: Tuesday opens in New York (17:00-19:00), and a high at 19:30
    // New York, with New York still running when Asia opened, is NY/As's (02:30 server time)
    {Tip(3);FPZoneConfig keep=g_zact;int ny=FindZone(g_zact,"New York");g_zact.zones[ny].end=1200;
     PPSetBar(2026,11,23,19,30,1.1,1.1080,1.0999,1.1);Chart();
     auto t=Tip(3);
     CHECK(t[7]=="Profile\tNY/As HOD 02:30"+ar+"Ldn LOD 12:12" && t[8]=="Path\tNY"+sp+"NY/As HH"+sp+"Asia LL"+sp+"Ldn LL");
     g_zact=keep;PPSetBar(2026,11,23,19,30,1.1,1.1001,1.0999,1.1);Chart();}
    // 1.72.04: on H1 and lower, open chart space shows the day there, as a D1 chart would (Zones on or off)
    {std::vector<string> d1=Tip(3);
     _Period=PERIOD_H1;g_tf=TFIndex(PERIOD_H1);std::vector<MqlRates> keep_chart=g_chart;g_chart.clear();   // no candle under the pointer
     long xt=g_xy_t0;g_xy_t0=SV(2026,11,24,0,0);                                          // x 600: Tuesday 10:00 New York
     MQLArr<string> tl;color ac=clrNONE;
     CHECK(g_zact.day_info && DayInfoAt(600,400,tl,ac) && tl.v==d1 && tl.v.size()==9);
     CHECK(DayInfoAt(0,400,tl,ac) && tl.v==d1);                                           // its first minute
     g_zact.enabled=false;CHECK(DayInfoAt(600,400,tl,ac));g_zact.enabled=true;            // Zones off: still
     g_xy_t0=SV(2026,11,28,0,0);CHECK(!DayInfoAt(600,400,tl,ac));                        // Saturday: no day
     g_xy_t0=SV(2026,11,24,0,0);
     g_zact.day_info=false;CHECK(!DayInfoAt(600,400,tl,ac));g_zact.day_info=true;         // switched off in Visualization
     _Period=PERIOD_H4;g_tf=TFIndex(PERIOD_H4);CHECK(!DayInfoAt(600,400,tl,ac));          // above H1: not
     _Period=PERIOD_M5;g_tf=TFIndex(PERIOD_M5);CHECK(DayInfoAt(600,400,tl,ac) && tl.v==d1);
     // through the hover, with nothing else under the pointer
     {bool z=g_zact.enabled;g_zact.enabled=false;g_count=0;g_pact.enabled=false;g_mouse_in=true;g_prev_down=false;g_mouse_x=600;g_mouse_y=400;
      HideTip();UpdateHover();CHECK(!HitUI(600,400) && g_tip_visible && g_tip_key.find("Profile\tLdn LOD 12:12")!=string::npos);
      g_zact.day_info=false;HideTip();UpdateHover();CHECK(!g_tip_visible);g_zact.day_info=true;
      bool hc=InpHoverCandleInfo,hf=InpHoverFibInfo;InpHoverCandleInfo=false;InpHoverFibInfo=false;   // no other hover info at all: the day's still
      HideTip();UpdateHover();CHECK(g_tip_visible && g_tip_key.find("Profile\t")!=string::npos);InpHoverCandleInfo=hc;InpHoverFibInfo=hf;
      g_zact.enabled=z;HideTip();g_mouse_in=false;}
     g_xy_t0=xt;g_chart=keep_chart;_Period=PERIOD_D1;g_tf=TFIndex(PERIOD_D1);}
    // ... its switch: the Zones window, Visualization (previewed at once); saved in a spare bit of the zone settings,
    // set when off, so files without it (and the versions before, which ignore it) read it on
    {FPZoneConfig kc=g_zcfg;g_zcfg=g_zact;OpenZones();CHECK(g_zeditor);g_ztab=1;g_ui_dirty=true;BuildUI();
     CHECK(RegFind(UIS("Z.DayInfo"))>=0 && g_texts[UIS("Z.DayInfo")]=="[x] Day info in open space (H1 and lower)");
     Click(UIS("Z.DayInfo"));CHECK(!g_zedit.day_info && !g_zact.day_info);
     CloseZones();CHECK(!g_zeditor && g_zact.day_info);g_zcfg=kc;
     FPZoneConfig d;FPZoneDefaults(d,false);CHECK(d.day_info);d.day_info=false;CHECK(FPZWriteFile("di.zones",d));
     auto Flags=[&](){return (int)((uchar)g_disk["di.zones"][8]|((uchar)g_disk["di.zones"][9]<<8)|((uchar)g_disk["di.zones"][10]<<16)|((uchar)g_disk["di.zones"][11]<<24));};
     FPZoneConfig r;CHECK((Flags()&(1<<15))!=0 && FPZReadFile("di.zones",r) && !r.day_info && r.hover==d.hover);
     d.day_info=true;CHECK(FPZWriteFile("di.zones",d) && (Flags()&(1<<15))==0 && FPZReadFile("di.zones",r) && r.day_info);}
    // other timeframes keep their candle info as it was
    {_Period=PERIOD_H1;g_tf=TFIndex(PERIOD_H1);auto t=Tip(3);CHECK(t.size()==7 && t[0]==TimeToString(g_chart[3].time,TIME_DATE|TIME_MINUTES) && t[1]=="EURUSD  H1");}
    // ---- the week: Mon up, Tue up, Wed down (the week's low), Thu up (the week's high), Fri down
    Week();
    auto Day=[&](int d,double o,double h,double l,double c,int hh,int lh)   // New York date d (its 17:00 close): open, high at hh:00, low at lh:00, close
      {PPSetBar(2026,11,d-1,18,0,o,std::max(o,1.1001),std::min(o,1.0999),1.1);PPSetBar(2026,11,d,16,59,1.1,std::max(c,1.1001),std::min(c,1.0999),c);
       PPSetBar(2026,11,d,hh,0,1.1,h,1.0999,1.1);PPSetBar(2026,11,d,lh,0,1.1,1.1001,l,1.1);};
    Day(23,1.1000,1.1040,1.0960,1.1020,2,9);Day(24,1.1020,1.1060,1.0990,1.1050,3,10);Day(25,1.1050,1.1055,1.0940,1.0980,4,11);
    Day(26,1.0980,1.1100,1.0970,1.1090,5,12);Day(27,1.1090,1.1095,1.0975,1.1010,6,13);
    _Period=PERIOD_W1;g_tf=TFIndex(PERIOD_W1);
    {MqlRates w{};w.time=SV(2026,11,21,17,0);w.open=1.1;w.high=1.11;w.low=1.094;w.close=1.101;g_chart.assign(1,w);}   // its candle: Sunday 00:00 server
    {auto t=Tip(0);
     CHECK(t.size()==11 && t[0]=="Week of "+TimeToString(SV(2026,11,22,17,0),TIME_DATE) && t[1]=="EURUSD  W1");
     // Thursday's low: Friday stayed above it; every other daily high and low a later day took (the week's own and
     // Friday's not counted)
     CHECK(t[7]=="Week\tWed LOW"+ar+"Thu HOW" && t[8]=="Unswept\tThu L" && t[9]=="Closes\t3 up"+dt+"2 down" && t[10]=="Longest\t2 up"+dt+"1 down");}
    // all eleven lines are shown: the hover info is drawn tall enough (1.72.01 cut it off after about nine)
    {MQLArr<string> tl;color ac=clrNONE;CandleTip(0,tl,ac);HideTip();ShowTip(100,100,tl,ac);CHECK(g_tip_visible && g_tip_h==2*U(7)+11*(14+U(2)));HideTip();}
    // one day makes both; Thursday's high left too
    PPSetBar(2026,11,25,4,0,1.1,1.1200,1.0999,1.1);
    {auto t=Tip(0);CHECK(t[7]=="Week\tWed HOW+LOW" && t[8]=="Unswept\tThu H L");}
    PPSetBar(2026,11,25,4,0,1.1,1.1055,1.0999,1.1);
    // Friday reaching Thursday's low without trading through it leaves it
    PPSetBar(2026,11,27,13,0,1.1,1.1001,1.0970,1.1);
    {auto t=Tip(0);CHECK(t[8]=="Unswept\tThu L");}
    // Friday takes Thursday's low: none left; Friday closing where it opened
    PPSetBar(2026,11,27,13,0,1.1,1.1001,1.0965,1.1);PPSetBar(2026,11,27,16,59,1.1,1.1090,1.0999,1.1090);
    {auto t=Tip(0);CHECK(t[8]=="Unswept\tnone" && t[9]=="Closes\t3 up"+dt+"1 down"+dt+"1 flat" && t[10]=="Longest\t2 up"+dt+"1 down");}
    _Period=was;g_tf=TFIndex(PERIOD_H1);g_bars=keep_bars;g_chart.clear();g_tf_real=false;g_ct_day=0;g_zact=keep_zones;ZoneResolveBroker();
   }

   // ==== 1.72.05: the clock times are shown in: the broker's server time to start with, or New York time (Zones window,
   // Visualization). Zone and session times are entered in New York time either way. A broker on New York + 7 h.
   {FPZoneConfig keep=g_zact;FPZoneDefaults(g_zact,false);g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();
    datetime t=SV(2026,11,17,5,12);long now=g_test_now;g_test_now=SV(2026,11,17,10,15);
    CHECK(g_zact.clock==0 && FPPTimeText(t)=="Tue 12:12" && LSWhen(t)=="Tue 12:12" && CTClock(t)=="12:12" && FPShowStamp(t)=="2026.11.17 12:12" && FPShowMinute(120)==540);
    ZoneFireAlert("London KZ",120,true);CHECK(g_status.find("(09:00 server time)")!=string::npos);
    CHECK(FPShowMinute(1140)==1560-1440 && FPPTimeText(SV(2026,11,16,19,30))=="Tue 02:30");   // Monday 19:30 New York: Tuesday 02:30 on the server
    g_zact.clock=1;
    CHECK(FPPTimeText(t)=="Tue 05:12 New York" && LSWhen(t)=="Tue 05:12" && CTClock(t)=="05:12" && FPShowStamp(t)=="2026.11.17 05:12 New York" && FPShowMinute(120)==120);
    ZoneFireAlert("London KZ",120,true);CHECK(g_status.find("(02:00 New York)")!=string::npos);
    CHECK(FPPTimeText(SV(2026,11,16,19,30))=="Mon 19:30 New York");
    // an intraday candle's time
    {int was=_Period;_Period=PERIOD_H1;g_tf=TFIndex(PERIOD_H1);MqlRates r{};r.time=t;r.open=1.1;r.high=1.1;r.low=1.1;r.close=1.1;
     std::vector<MqlRates> kc=g_chart;g_chart.assign(1,r);
     MQLArr<string> tl;color ac=clrNONE;CandleTip(0,tl,ac);CHECK(tl.v[0]=="2026.11.17 05:12 New York");
     g_zact.clock=0;CandleTip(0,tl,ac);CHECK(tl.v[0]==TimeToString(t,TIME_DATE|TIME_MINUTES));
     g_chart=kc;_Period=was;g_tf=TFIndex(PERIOD_H1);}
    // a server behind New York (GMT-5 all year, New York on summer time): its minute wraps back across midnight
    {g_zact.broker_mode=2;g_zact.broker_gmt=-5;ZoneResolveBroker();g_test_now=(datetime)FPNYToServer(NY(2026,7,1,12,0),g_zmode,g_zgmt);
     CHECK(FPShowMinute(30)==1410);   // 00:30 New York (EDT) = 23:30 on the server
     g_zact.broker_mode=1;g_zact.broker_gmt=2;ZoneResolveBroker();g_test_now=SV(2026,11,17,10,15);}
    // the setting: bit 16 of the zone settings flags, set for New York; files without it read server time
    {FPZoneConfig d;FPZoneDefaults(d,false);CHECK(d.clock==0);d.clock=1;CHECK(FPZWriteFile("ck.zones",d));
     auto Flags=[&](){return (int)((uchar)g_disk["ck.zones"][8]|((uchar)g_disk["ck.zones"][9]<<8)|((uchar)g_disk["ck.zones"][10]<<16)|((uchar)g_disk["ck.zones"][11]<<24));};
     FPZoneConfig r;CHECK((Flags()&(1<<16))!=0 && FPZReadFile("ck.zones",r) && r.clock==1 && r.day_info);
     d.clock=0;CHECK(FPZWriteFile("ck.zones",d) && (Flags()&(1<<16))==0 && FPZReadFile("ck.zones",r) && r.clock==0);}
    // the Zones window, Visualization: Server and New York, previewed at once
    {FPZoneConfig kc=g_zcfg;g_zcfg=g_zact;OpenZones();g_ztab=1;g_ui_dirty=true;BuildUI();
     CHECK(g_zeditor && RegFind(UIS("Z.ClockS"))>=0 && RegFind(UIS("Z.ClockN"))>=0 && g_reg[RegFind(UIS("Z.ClockS"))].bg==(int)clrLightSteelBlue);
     Click(UIS("Z.ClockN"));CHECK(g_zedit.clock==1 && g_zact.clock==1);g_ui_dirty=true;BuildUI();
     CHECK(g_reg[RegFind(UIS("Z.ClockN"))].bg==(int)clrLightSteelBlue && g_reg[RegFind(UIS("Z.ClockS"))].bg==(int)clrWhite);
     Click(UIS("Z.ClockS"));CHECK(g_zedit.clock==0 && g_zact.clock==0);CloseZones();g_zcfg=kc;}
    g_zact=keep;ZoneResolveBroker();g_test_now=now;}

   std::printf(fails?"%d FAILED\n":"all tests passed\n",fails);
   return fails?1:0;
  }
