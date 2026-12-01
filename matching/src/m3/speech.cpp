// Mission speech queue (navigator voice lines picked from the mission event list).
#include "matching.h"

struct Event_m3sp
{
    int type;
    int sub;
    char pick;
};

struct Item_m3sp
{
    char pad0[0x58];
    Event_m3sp *ev;
};

struct Node_m3sp
{
    Item_m3sp *item;
    Node_m3sp *next;
};

struct List_m3sp
{
    char pad0[0xc];
    Node_m3sp *head;
    Node_m3sp *tail;
    Node_m3sp *cur;
};

struct Voice_m3sp
{
    unsigned short id;
    unsigned short pad;
};

struct Speech_m3sp
{
    char pad0[0x7c];
    List_m3sp *list;
    char pad80[0xec - 0x80];
    int state;
    int count;
    int idx;
    unsigned short ids[3];
    int FUN_481bc0();
};

int FUN_427700(unsigned short id);
int FUN_580f40();
extern const Voice_m3sp g_5b44ec[];
extern const unsigned short g_64f0c8[];

// NONMATCHING: block layout (the empty-list exit is placed at the end), state++ is inc [mem] instead of load/inc/store
int Speech_m3sp::FUN_481bc0()
{
    if (state > 2)
        return 0;
    switch (state)
    {
    case 0:
    {
        List_m3sp *l = list;
        Node_m3sp *n = l->head;
        l->cur = n;
        Item_m3sp *it;
        if (!n || !(it = n->item))
        {
            state = 2;
            ids[0] = 0;
            return 0;
        }
        do
        {
            Event_m3sp *ev = it->ev;
            unsigned short id;
            switch (ev->type)
            {
            case 1: id = 0x808a; break;
            case 2: id = 0x8087; break;
            case 3: id = 0x8088; break;
            case 4: id = 0x8089; break;
            case 5: id = 0x808b; break;
            case 6: id = 0x808c; break;
            case 7: id = 0x808d; break;
            case 8: id = 0x808e; break;
            case 10: id = 0x8084; break;
            case 11:
                switch (ev->sub)
                {
                case 0: id = 0x80a5; break;
                case 1: id = 0x8072; break;
                default: goto next;
                }
                break;
            case 12: id = 0x808f; break;
            case 13:
                ev->pick = (char)(FUN_580f40() % 6);
                switch (ev->pick)
                {
                case 0: id = 0x806c; break;
                case 1: id = 0x806d; break;
                case 2: id = 0x806e; break;
                case 3: id = 0x806f; break;
                case 4: id = 0x8070; break;
                case 5: id = 0x8071; break;
                default: goto next;
                }
                break;
            case 14: id = 0x8091; break;
            case 15: id = 0x8073; break;
            case 16:
                switch (ev->sub)
                {
                case 0: id = 0x807e; break;
                case 1: id = 0x807f; break;
                case 2:
                {
                    Item_m3sp *a = list->head ? list->head->item : 0;
                    Item_m3sp *b = list->tail ? list->tail->item : 0;
                    if (a == b)
                    {
                        id = 0x8074;
                        ev->pick = -1;
                        break;
                    }
                    ev->pick = (char)(FUN_580f40() % 7);
                    switch (ev->pick)
                    {
                    case 0: id = 0x8076; break;
                    case 1: id = 0x8077; break;
                    case 2: id = 0x8078; break;
                    case 3: id = 0x8079; break;
                    case 4: id = 0x807a; break;
                    case 5: id = 0x807b; break;
                    case 6: id = 0x807c; break;
                    default: goto next;
                    }
                    break;
                }
                case 3: id = 0x8080; break;
                case 4: id = 0x8081; break;
                case 5: id = 0x807d; break;
                case 6:
                    id = 0x8082;
                    ev->pick = (char)(FUN_580f40() % 3);
                    break;
                default: goto next;
                }
                break;
            case 17: id = 0x8092; break;
            case 18: id = 0x8094; break;
            case 19: id = 0x8085; break;
            case 20: id = 0x8090; break;
            case 21: id = 0x8083; break;
            case 22: id = 0x8093; break;
            case 23: id = 0x8086; break;
            case 24: id = 0x8095; break;
            default: goto next;
            }
            {
                int c = count;
                for (int i = 0; i < count; i++)
                    if (id == (unsigned short)(ids[i] & 0x80ff))
                        goto next;
                ids[c] = g_64f0c8[c] | id;
                count++;
            }
        next:
            l = list;
            n = l->cur;
            if (!n)
                break;
            n = n->next;
            l->cur = n;
        } while (n && (it = n->item) != 0);
        if (count < 3)
            ids[count] = 0;
        state++;
        count = 0;
        return 1;
    }
    case 1:
    {
        int i = count;
        unsigned short id = ids[i];
        if (i < 3 && id)
        {
            if (!FUN_427700(id))
                count++;
            return 1;
        }
        state = 2;
        idx = FUN_580f40() % 4;
        return 1;
    }
    case 2:
        if (FUN_427700(g_5b44ec[idx].id))
            return 1;
        state++;
        return 0;
    }
    return 1;
}

KEEP_METHOD(int, Speech_m3sp, FUN_481bc0, ())
