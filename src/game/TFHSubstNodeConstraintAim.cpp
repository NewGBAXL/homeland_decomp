// main.dol 0x80043010-0x80043850: TFHSubstNodeConstraintAim, the instance
// of an aim constraint: it rotates the constrained matrix so that one axis
// points at the target's position, with a second axis towards world up.
#define CLS TFHSubstNodeConstraintAim
#define NODE TFHNodeConstraintAim
#include "game/TFHSubstNodeConstraint.inc"

extern "C" void PSVECScale(const Vec* src, Vec* dst, f32 scale);

void TFHSubstNodeConstraintAim::Vfunc30(MtxPtr mtx, u8 world) const {
    Mtx targetMtx;
    Mtx aimMtx;
    Mtx inv;
    TFHSubstNodeTransform* target = mTarget;
    if (target == 0) {
        while (true) {}
    }
    if (world) {
        target->CalcWorldMatrix(targetMtx);
    } else {
        PSMTXCopy(target->mMtx, targetMtx);
    }
    Vec aim = {0.0f, 0.0f, 0.0f};
    aim.x = targetMtx[0][3] - mtx[0][3];
    aim.y = targetMtx[1][3] - mtx[1][3];
    aim.z = targetMtx[2][3] - mtx[2][3];
    Vec up = {0.0f, 1.0f, 0.0f};
    CalcAimMatrix(aimMtx, aim, up, mNode->mAimAxis, mNode->mUpAxis);
    PSMTXCopy(mtx, inv);
    inv[0][3] = 0.0f;
    inv[1][3] = 0.0f;
    inv[2][3] = 0.0f;
    PSMTXInverse(inv, inv);
    NormalizeRows(inv);
    PSMTXConcat(inv, aimMtx, aimMtx);
    PSMTXConcat(mtx, aimMtx, mtx);
}

void TFHSubstNodeConstraintAim::CalcAimMatrix(MtxPtr out, const Vec& aim, const Vec& up, int aimAxis,
                                              int upAxis) const {
    Vec a = aim;
    Vec u = up;
    Vec side;
    f32 mag = PSVECMag(&a);
    if (0.0f != mag) {
        PSVECScale(&a, &a, 1.0f / mag);
    } else {
        a.x = 1.0f;
    }
    PSVECCrossProduct(&a, &u, &side);
    mag = PSVECMag(&side);
    if (0.0f != mag) {
        PSVECScale(&side, &side, 1.0f / mag);
    } else {
        if (0.0f != a.x || 0.0f != a.z) {
            side.x = -a.z;
            side.y = 0.0f;
            side.z = a.x;
        } else {
            side.x = a.y;
            side.y = 0.0f;
        }
        side.z = 1.0f;
    }
    PSVECCrossProduct(&side, &a, &u);
    if (aimAxis >= 3) {
        PSVECScale(&a, &a, -1.0f);
        PSVECScale(&side, &side, -1.0f);
        aimAxis -= 3;
    }
    if (upAxis >= 3) {
        PSVECScale(&u, &u, -1.0f);
        PSVECScale(&side, &side, -1.0f);
        upAxis -= 3;
    }
    if (aimAxis >= 3) {
        while (true) {}
    }
    if (upAxis >= 3) {
        while (true) {}
    }
    if (aimAxis == upAxis) {
        while (true) {}
    }
    PSMTXIdentity(out);
    switch (aimAxis) {
    case 0:
        out[0][0] = a.x;
        out[1][0] = a.y;
        out[2][0] = a.z;
        switch (upAxis) {
        case 1:
            out[0][1] = u.x;
            out[1][1] = u.y;
            out[2][1] = u.z;
            out[0][2] = side.x;
            out[1][2] = side.y;
            out[2][2] = side.z;
            break;
        case 2:
            out[0][2] = u.x;
            out[1][2] = u.y;
            out[2][2] = u.z;
            out[0][1] = -side.x;
            out[1][1] = -side.y;
            out[2][1] = -side.z;
            break;
        }
        break;
    case 1:
        out[0][1] = a.x;
        out[1][1] = a.y;
        out[2][1] = a.z;
        switch (upAxis) {
        case 0:
            out[0][0] = u.x;
            out[1][0] = u.y;
            out[2][0] = u.z;
            out[0][2] = -side.x;
            out[1][2] = -side.y;
            out[2][2] = -side.z;
            break;
        case 1:
            break;
        case 2:
            out[0][2] = u.x;
            out[1][2] = u.y;
            out[2][2] = u.z;
            out[0][0] = side.x;
            out[1][0] = side.y;
            out[2][0] = side.z;
            break;
        }
        break;
    case 2:
        out[0][2] = a.x;
        out[1][2] = a.y;
        out[2][2] = a.z;
        switch (upAxis) {
        case 0:
            out[0][0] = u.x;
            out[1][0] = u.y;
            out[2][0] = u.z;
            out[0][1] = side.x;
            out[1][1] = side.y;
            out[2][1] = side.z;
            break;
        case 1:
            out[0][1] = u.x;
            out[1][1] = u.y;
            out[2][1] = u.z;
            out[0][0] = -side.x;
            out[1][0] = -side.y;
            out[2][0] = -side.z;
            break;
        }
        break;
    }
}
