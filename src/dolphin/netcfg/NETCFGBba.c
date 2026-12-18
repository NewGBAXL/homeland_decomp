/* Dolphin SDK NETCFG: the getters for the selected copy's settings (see
 * NETCFG.c). Each returns NETCFG_RESULT_NOT_INIT before NETCFGSetConfigData. */
#include <dolphin/netcfg/netcfg.h>

s32 NETCFGGetConnectionType(u8* type) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        switch (data->type) {
        case NETCFG_TYPE_DHCP:
            *type = data->type;
            break;
        case NETCFG_TYPE_PPPOE:
            *type = data->type;
            break;
        case NETCFG_TYPE_STATIC:
            *type = data->type;
            break;
        case NETCFG_TYPE_NONE:
            *type = data->type;
            break;
        default:
            *type = NETCFG_TYPE_DHCP;
            break;
        }
    }
    return result;
}

static inline u16 GetDnsFlag(NETCFGData* data) {
    if (data != NULL) {
        return data->flags & NETCFG_FLAG_DNS;
    }
}

s32 NETCFGGetDnsAddress(s32 index, u32* address) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else if (GetDnsFlag(data) == 1) {
        switch (index) {
        case 0:
            *address = data->dns[0] != 0 ? data->dns[0] : data->dns[1];
            break;
        case 1:
            *address = data->dns[0] != 0 ? data->dns[1] : 0;
            break;
        }
    } else {
        *address = 0;
    }
    if (*address == 0) {
        result = NETCFG_RESULT_NO_DNS;
    }
    return result;
}

s32 NETCFGGetConnectionId(char** user) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *user = data->user;
    }
    return result;
}

s32 NETCFGGetConnectionPassword(char** password) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        if (!(data->flags & NETCFG_FLAG_PASSWORD)) {
            result = NETCFG_RESULT_NO_SETTING;
        }
        *password = (char*)__NETCFGWork->password;
    }
    return result;
}

s32 NETCFGGetMtu(u32* mtu) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        switch (data->mtu) {
        case 576:
            *mtu = data->mtu;
            break;
        case 1500:
            *mtu = data->mtu;
            break;
        case 1454:
            *mtu = 1400;
            break;
        default:
            *mtu = 1400;
            break;
        }
    }
    return result;
}

s32 NETCFGGetIpAddress(u32* address) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *address = data->type == NETCFG_TYPE_STATIC ? data->address : 0;
    }
    return result;
}

s32 NETCFGGetNetmask(u32* netmask) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *netmask = data->type == NETCFG_TYPE_STATIC ? data->netmask : 0;
    }
    return result;
}

s32 NETCFGGetDefaultRouter(u32* gateway) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *gateway = data->type == NETCFG_TYPE_STATIC ? data->gateway : 0;
    }
    return result;
}

s32 NETCFGGetDhcpHostname(char** name) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *name = data->hostName;
    }
    return result;
}

s32 NETCFGGetPppoeServiceName(char** name) {
    s32 result = NETCFG_RESULT_READY;
    NETCFGData* data = __NETCFGWork->data;

    if (data == NULL) {
        result = NETCFG_RESULT_NOT_INIT;
    } else {
        *name = data->serviceName;
    }
    return result;
}
