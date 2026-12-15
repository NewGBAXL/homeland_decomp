// The server's auth message (mtStreamOutputBuffer.cpp).

u8 WriteAuth(mtStreamOutputBuffer* out, MpsAuth* auth) {
    out->Write(auth->len1);
    if (auth->len1 && auth->len1 != out->Write(auth->data1, auth->len1, 0, 2)) {
        return 0;
    }
    out->Write(auth->len2);
    if (auth->len2 && auth->len2 != out->Write(auth->data2, auth->len2, 0, 2)) {
        return 0;
    }
    if (mtStreamOutputBuffer::sError != -1) {
        return 0;
    }
    return 1;
}

// The server object's message pool and send (other units).
class mpsMessagePool {
public:
    virtual ~mpsMessagePool();
    virtual mpsMessage* Acquire(int flags);
    virtual void Release(mpsMessage* msg);
};
extern "C" {
extern u8* lbl_4_bss_BD7F4; // the server
u8 fn_4_EB40C(u8* server, mpsMessage* msg);
}

u8 mpsSendAuth(MpsAuth* auth) {
    mpsMessage* msg;
    u8* server = lbl_4_bss_BD7F4;
    msg = ((mpsMessagePool*)(server + 0x1FC))->Acquire(0);
    if (!msg) {
        return 0;
    }
    msg->mId = 0x7000;
    u8 ok = WriteAuth(msg->Writer(), auth);
    msg->Finish();
    if (ok) {
        ok = fn_4_EB40C(server, msg);
    }
    ((mpsMessagePool*)(server + 0x1FC))->Release(msg);
    return ok;
}
