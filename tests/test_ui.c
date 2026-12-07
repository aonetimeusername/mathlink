#include "stubs/stub.h"
const font_t font_math=0;
const usb_interface_t usb_ff_bulk=0;
#define main calculator_entry
#include "../calculator/main.c"
#undef main
#define FORMS KEY_OPTN,KEY_DOWN,KEY_DOWN,KEY_DOWN,KEY_EXE
#define KEYS(...) do {int k[]={__VA_ARGS__};memcpy(queue_keys,k,sizeof k);queue_count=sizeof k/sizeof *k;queue_pos=0;}while(0)
int main(int argc,char **argv){
 assert(argc==2);int test=atoi(argv[1]);
 if(test==1){KEYS(FORMS,KEY_EXE,KEY_EXE,KEY_NEG,KEY_2,KEY_F1,KEY_1,KEY_F1,KEY_3,KEY_F1,KEY_4,KEY_F1,KEY_MENU);calculator_entry();assert(screen==TASK_RESULT);assert(strstr(answer,"Distance=sqrt(34)"));assert(strstr(question,"A=(-2,1), B=(3,4)"));}
 if(test==2){strcpy(question,"unsent question");cursor=strlen(question);KEYS(FORMS,KEY_EXE,KEY_EXE,KEY_2,KEY_EXIT,KEY_MENU);calculator_entry();assert(!task_active);assert(!strcmp(question,"unsent question"));}
 if(test==3){KEYS(FORMS,KEY_DOWN,KEY_DOWN,KEY_EXE,KEY_EXE,KEY_3,KEY_MUL,KEY_XOT,KEY_ADD,KEY_2,KEY_F1,KEY_XOT,KEY_SQUARE,KEY_ADD,KEY_4,KEY_F1,KEY_F4,KEY_F4,KEY_MENU);calculator_entry();assert(screen==TASK_REVIEW);assert(strstr(question,"f(g(x))"));assert(strstr(question,"x^2+4"));}
 if(test==4){KEYS(FORMS,KEY_EXE,KEY_EXE,KEY_1,KEY_DIV,KEY_0,KEY_F1,KEY_MENU);calculator_entry();assert(screen==TASK_FIELD);assert(field_index==0);assert(strstr(status,"not 1/0"));}
 if(test==5){start_task(T_EVAL);strcpy(question,"x^2+4");cursor=strlen(question);cache_response("old answer");assert(screen==TASK_FIELD);assert(!strcmp(question,"x^2+4"));assert(!strcmp(latest_answer,"old answer"));}
 if(test==6){start_task(T_EVAL);fake_open=connected=true;start_voice();assert(voice_in_field);fake_message=true;fake_type="transcript";fake_body="1|x^2+4";receive();assert(screen==DRAFT);KEYS(KEY_F1,KEY_MENU);calculator_entry();assert(screen==TASK_FIELD);assert(field_index==1);assert(!strcmp(field_values[0],"x^2+4"));assert(!question[0]);}
 if(test==7){start_task(T_SLOPE);strcpy(question,"2");cursor=1;next_field(false);strcpy(question,"3");cursor=1;next_field(false);strcpy(question,"4");cursor=1;next_field(false);assert(screen==TASK_RESULT);edit_task();assert(!strcmp(question,"2"));strcpy(question,"-1");cursor=2;next_field(false);next_field(false);next_field(false);assert(strstr(answer,"c=C/B=7"));}
 if(test==8){strcpy(question,"solve x^2=9");cursor=strlen(question);KEYS(KEY_F4,KEY_EXIT,KEY_MENU);calculator_entry();assert(screen==COMPOSE);assert(!strcmp(question,"solve x^2=9"));assert(phrase_query[0]==0);}
 if(test==9){KEYS(KEY_MENU);calculator_entry();assert(restart_calls==1&&restart_enabled==1);KEYS(KEY_MENU);calculator_entry();assert(restart_calls==2&&restart_enabled==1);}
 if(test==1||test==2||test==3||test==4||test==6||test==8)assert(restart_enabled==1);

 if(test==10){strcpy(question,"f(x)=2*x+1; ");cursor=strlen(question);KEYS(KEY_F4,KEY_LEFTP,KEY_8,KEY_2,KEY_EXE,KEY_MENU);calculator_entry();assert(screen==COMPOSE);assert(!strcmp(question,"f(x)=2*x+1; Find the inverse function f^-1(x)"));assert(cursor==(int)strlen(question));}
 if(test==11){KEYS(KEY_F4,KEY_COS,KEY_2,KEY_XOT,KEY_ARROW,KEY_EXE,KEY_7,KEY_MENU);calculator_entry();assert(!strcmp(question,"Evaluate f(7)"));assert(cursor==(int)strlen(question)-1);}
 if(test==12){strcpy(question," +5");cursor=0;open_phrases();strcpy(phrase_query,"eval");filter_phrases();phrase_key(KEY_EXE);insert("7");assert(!strcmp(question,"Evaluate f(7) +5"));}
 if(test==13){memset(question,'a',QCAP-2);question[QCAP-2]=0;cursor=QCAP-2;open_phrases();phrase_key(KEY_EXE);assert((int)strlen(question)==QCAP-2);assert(cursor==QCAP-2);assert(screen==COMPOSE);}
 if(test==14){strcpy(question,"unsent draft");cursor=3;open_phrases();strcpy(phrase_query,"zzzz");filter_phrases();assert(!phrase_total);phrase_key(KEY_EXE);assert(screen==PHRASES);assert(!strcmp(question,"unsent draft"));phrase_key(KEY_F3);assert(phrase_total==phrase_count);phrase_key(KEY_EXIT);assert(screen==COMPOSE&&cursor==3);}
 if(test==15){strcpy(question,"f=x^2");cursor=5;open_phrases();strcpy(phrase_query,"inv");filter_phrases();cache_response("old model answer");assert(screen==PHRASES);assert(!strcmp(phrase_query,"inv"));assert(!strcmp(question,"f=x^2"));assert(!strcmp(latest_answer,"old model answer"));}
 if(test==16){open_phrases();phrase_key(KEY_UP);assert(phrase_selected==0);for(int i=0;i<phrase_count+10;i++)phrase_key(KEY_DOWN);assert(phrase_selected==phrase_count-1);assert(phrase_top+PHRASE_ROWS==phrase_total);phrase_key(KEY_F5);assert(phrase_selected==phrase_count-1-PHRASE_ROWS);}
 if(test==17){int hits[PHRASE_LIMIT];int n=phrase_search("INV",hits,PHRASE_LIMIT);assert(n>=2);assert(!strcmp(phrases[hits[0]].text,"Find the inverse function f^-1(x)"));n=phrase_search("line perp",hits,PHRASE_LIMIT);assert(n>=1);assert(strstr(phrases[hits[0]].text,"perpendicular"));n=phrase_search("3sf",hits,PHRASE_LIMIT);assert(n>=1);assert(strstr(phrases[hits[0]].text,"3 significant"));n=phrase_search("range",hits,PHRASE_LIMIT);assert(n>=2);assert(strstr(phrases[hits[0]].label,"domain and range"));assert(phrase_search("dr",hits,PHRASE_LIMIT)>=1);assert(phrase_search("zzzz",hits,PHRASE_LIMIT)==0);assert(phrase_search("",hits,1)==1);assert(phrase_search("",NULL,0)==0);}

 if(test==18){int hits[PHRASE_LIMIT];int n=phrase_search("evaluate f",hits,PHRASE_LIMIT);assert(n>0);assert(!strncmp(phrases[hits[0]].label,"Evaluate f",10));n=phrase_search("write down expression",hits,PHRASE_LIMIT);assert(n>=2);assert(!strcmp(phrases[hits[0]].label,"Write down an expression for f^-1(x)"));n=phrase_search("CALCULATE VALUE",hits,PHRASE_LIMIT);assert(n>0);assert(!strncmp(phrases[hits[0]].label,"Calculate the value",19));}
 if(test==19){int hits[PHRASE_LIMIT];int n=phrase_search("",hits,PHRASE_LIMIT);assert(n==phrase_count);assert(phrase_count==330);for(int i=0;i<n;i++)assert(hits[i]==i);n=phrase_search("function",hits,PHRASE_LIMIT);for(int i=0;i<n;i++)for(int j=0;j<i;j++)assert(hits[i]!=hits[j]);int bounded[3]={9,9,123456};assert(phrase_search("",bounded,2)==2);assert(bounded[2]==123456);}
 if(test==20){int hits[PHRASE_LIMIT];int n=phrase_search("simplify sqrt",hits,PHRASE_LIMIT);assert(n>0);assert(!strcmp(phrases[hits[0]].label,"Simplify sqrt(...)"));strcpy(question,"");cursor=0;open_phrases();strcpy(phrase_query,"simplify sqrt");filter_phrases();phrase_key(KEY_EXE);assert(!strcmp(question,"Simplify sqrt()"));assert(cursor==14);insert("72");assert(!strcmp(question,"Simplify sqrt(72)"));
  n=phrase_search("single fraction",hits,PHRASE_LIMIT);assert(n>=2);assert(strstr(phrases[hits[0]].label,"single fraction"));
  n=phrase_search("asymptotes parallel",hits,PHRASE_LIMIT);assert(n>=1);assert(strstr(phrases[hits[0]].text,"y-axis"));
  n=phrase_search("table values",hits,PHRASE_LIMIT);assert(n>=1);assert(!strncmp(phrases[hits[0]].label,"Complete the table of values",28));
  n=phrase_search("local minimum",hits,PHRASE_LIMIT);assert(n>=1);
  n=phrase_search("rationalise",hits,PHRASE_LIMIT);assert(n>=1);
  n=phrase_search("surd",hits,PHRASE_LIMIT);assert(n>=5);
  strcpy(question,"");cursor=0;open_phrases();strcpy(phrase_query,"fraction symbol");filter_phrases();assert(phrase_total>=1);phrase_key(KEY_EXE);assert(!strcmp(question,"()/()"));assert(cursor==1);}
 assert(sent_questions==0);return 0;
}
