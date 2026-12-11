#pragma once
#include <cstdint>
struct Snapshot{int x,lane,eye;unsigned heading;uint64_t state;};
struct Api{void*(*create)();void(*destroy)(void*);bool(*enter)(void*,unsigned,int,bool);void(*tick)(void*,int,int);void(*prepare)(void*);Snapshot(*snapshot)(void*);void(*pixels)(void*,uint16_t*);};
#define DECLARE(p) extern "C"{void* p##create();void p##destroy(void*);bool p##enter(void*,unsigned,int,bool);void p##tick(void*,int,int);void p##prepare(void*);Snapshot p##snapshot(void*);void p##pixels(void*,uint16_t*);}
DECLARE(old_)
DECLARE(new_)
#define API(p) Api{p##create,p##destroy,p##enter,p##tick,p##prepare,p##snapshot,p##pixels}
