// from matohero src/gameapi/DynoSDK/Entities/RigidBody.cpp
extern "C" {
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/numtx.h"
}
#include "gameapi/DynoSDK/Entities/RigidBody.h"
#include "gameapi/DynoSDK/Entities/SpecialObj.h"
#include "gameapi/DynoSDK/Engine/Island.h"
#include "gameapi/DynoSDK/Engine/RigidMass.h"
#include "gameapi/DynoSDK/Geoms/Geom.h"

/* A body of the Dyno physics scene (PS2: gameapi/DynoSDK/Entities/RigidBody.cpp): its
 * shape, mass, optional NuSpecial and transform. The PC exe keeps 19 of the PS2's
 * methods; Turn, Clone, Initialise, the render methods and a few more were dropped.
 *
 * Methods the original inlines into others (`SetShape`, `SetRigidMass`, the tail of
 * `UpdateTransforms`) are written out where they're used, as each also has an out-of-line
 * copy here. */

RigidBody::RigidBody() {
    Previous = 0;
    Next = 0;
    Transform = *(VuMtx *)&numtx_identity;
    Pinned = 0;
    InScene = 0;
    Sleeping = 0;
    KeyFramed = 0;
    Hibernating = 0;
    OrigonalHState = 0;
    AppData = 0;
    MyIsland = 0;
    Geometry = 0;
    MySpecial = 0;
    MyRigidMass = 0;
    SleepCounter = 0;
}

RigidBody::RigidBody(RigidMass *Motion, Geom *Shape) {
    Previous = 0;
    Next = 0;
    Transform = *(VuMtx *)&numtx_identity;
    Pinned = 0;
    InScene = 0;
    Sleeping = 0;
    KeyFramed = 0;
    Hibernating = 0;
    OrigonalHState = 0;
    AppData = 0;
    MyIsland = 0;
    Geometry = 0;
    MySpecial = 0;
    SleepCounter = 0;
    MyRigidMass = Motion;
    if (Motion) {
        Motion->SetTransform(&Transform);
    }
    Geometry = Shape;
    Shape->Transform = &Transform;
    Shape->UpdateMinMax();
    Geometry->SetBody(this);
}

RigidBody::~RigidBody() {
    // NOLINTBEGIN(readability-delete-null-pointer): without the tests the compiler loads the pools in another order
    if (Geometry) {
        delete Geometry;
    }
    if (MySpecial) {
        delete MySpecial;
    }
    if (MyRigidMass) {
        delete MyRigidMass;
    }
    // NOLINTEND(readability-delete-null-pointer)
}

void RigidBody::SetRigidMass(RigidMass *Rm) {
    MyRigidMass = Rm;
    if (Rm) {
        Rm->SetTransform(&Transform);
    }
}

void RigidBody::SetTransform(VuMtx &T) {
    Transform = T;
    Transform.m[0][3] = 0.0f;
    Transform.m[1][3] = 0.0f;
    Transform.m[2][3] = 0.0f;
    Transform.m[3][3] = 1.0f;
    if (MyRigidMass) {
        MyRigidMass->SetTransform(&Transform);
    }
    if (Geometry) {
        Geometry->SetTransform(&Transform);
    }
    if (MySpecial && !MySpecial->Instance) {
        MySpecial->SetTransform(&Transform);
    }
}

VuMtx &RigidBody::GetTransform() {
    return Transform;
}

void RigidBody::UpdateTransforms() {
    if (MyRigidMass) {
        MyRigidMass->SetTransform(&Transform);
    }
    if (Geometry) {
        Geometry->SetTransform(&Transform);
    }
    if (MySpecial && !MySpecial->Instance) {
        MySpecial->SetTransform(&Transform);
    }
}

void RigidBody::SetShape(Geom *G) {
    Geometry = G;
    G->Transform = &Transform;
    G->UpdateMinMax();
    Geometry->SetBody(this);
}

void RigidBody::SetUserData(DynoUserData *Ud) {
    AppData = Ud;
}

void RigidBody::SetKeyFramed(bool KF) {
    KeyFramed = KF;
}

void RigidBody::Sleep() {
    Sleeping = 1;
    SleepCounter = 0;
}

void RigidBody::WakeUp() {
    Sleeping = 0;
    Hibernating = 0;
    SleepCounter = 0;
    if (MyIsland) {
        MyIsland->Active = 1;
    }
}

void RigidBody::Hibernate() {
    Hibernating = 1;
}

void RigidBody::RenderGeoms() {
    if (Geometry && Geometry->Type) {
        Geometry->Render();
    }
}

void RigidBody::RenderSpecial() {
    if (MySpecial) {
        MySpecial->Render(Transform);
    }
}

void RigidBody::IntegrateKeyFramed(float invdt) {
    VuMtx T;
    MySpecial->GetTransform(T);
    if (MyRigidMass) {
        MyRigidMass->BodgeVelocities(Transform, T, invdt);
    }
    Transform = T;
    if (MyRigidMass) {
        MyRigidMass->SetTransform(&Transform);
    }
    if (Geometry) {
        Geometry->SetTransform(&Transform);
    }
}

void RigidBody::UpdateSpecial() {
    if (MySpecial) {
        MySpecial->SetTransform(&Transform);
    }
}

void RigidBody::UpdateGeometry() {
    if (Geometry) {
        Geometry->UpdateMinMax();
    }
}

void RigidBody::SleepTest(float invdt) {
    RigidMass *m = MyRigidMass;
    if (m) {
        float lin = m->LinearVelocity.x * m->LinearVelocity.x + m->LinearVelocity.y * m->LinearVelocity.y +
                    m->LinearVelocity.z * m->LinearVelocity.z;
        float ang = m->AngularVelocity.x * m->AngularVelocity.x + m->AngularVelocity.y * m->AngularVelocity.y +
                    m->AngularVelocity.z * m->AngularVelocity.z;
        if (lin < 0.002f && ang < 0.003f) {
            if (!Sleeping) {
                SleepCounter++;
                Sleeping = SleepCounter > (int)(invdt * 0.5f);
            }
        } else if (Sleeping) {
            if (lin > 0.0001f || ang > 0.0001f) {
                SleepCounter = 0;
                Sleeping = 0;
            }
        }
        if (Sleeping) {
            SleepCounter = 0;
            m->LinearVelocity.Set(0.0f, 0.0f, 0.0f);
            MyRigidMass->AngularVelocity.Set(0.0f, 0.0f, 0.0f);
        }
    }
}

void RigidBody::Reset() {
    SpecialObj *sp = MySpecial;
    if (sp && !sp->Instance) {
        VuMtx T;

        NuMtxCopy((NUMTX *)&T[0], NuSpecialGetMtx(&sp->Handle));
        sp->SetTransform(&T);
        VuMtx S;
        MySpecial->GetTransform(S);
        SetTransform(S);
    }
    Sleeping = 0;
    Hibernating = OrigonalHState;
    if (MyRigidMass) {
        MyRigidMass->Reset();
    }
    if (MyRigidMass) {
        MyRigidMass->SetTransform(&Transform);
    }
    if (Geometry) {
        Geometry->SetTransform(&Transform);
    }
    if (MySpecial && !MySpecial->Instance) {
        MySpecial->SetTransform(&Transform);
    }
}

bool RigidBody::SetSpecial(NUHSPECIAL &Special, bool IsInstance) {
    if (!NuSpecialExistsFn(&Special)) {
        return false;
    }
    MySpecial = new SpecialObj(Special, IsInstance);
    MySpecial->Body = this;
    VuMtx T;
    MySpecial->GetTransform(T);
    SetTransform(T);
    return true;
}
