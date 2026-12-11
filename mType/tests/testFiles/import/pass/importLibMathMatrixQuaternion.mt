// MYT-634: Matrix3f, Matrix4f and Quaternion import and compile (their static
// calls were written `Class.method()`; the language spells them `Class::method()`),
// and every method that held such a call runs.
import { Vec3f } from "../../lib/math/Vec3f.mt";
import { Matrix3f } from "../../lib/math/Matrix3f.mt";
import { Matrix4f } from "../../lib/math/Matrix4f.mt";
import { Quaternion } from "../../lib/math/Quaternion.mt";

// Matrix3f.inverse: a singular matrix gives the identity.
print("m3 singular inverse is identity: " + Matrix3f::zero().inverse().equals(Matrix3f::identity()));
Matrix3f scale3 = Matrix3f::scale(2.0, 4.0, 8.0);
print("m3 inverse times m is identity: " + scale3.inverse().multiply(scale3).equals(Matrix3f::identity()));

// Matrix4f.inverse, translationFromVec, scaleUniform, scaleFromVec.
print("m4 singular inverse is identity: " + Matrix4f::zero().inverse().equals(Matrix4f::identity()));
Matrix4f moveBy = Matrix4f::translationFromVec(new Vec3f(1.0, 2.0, 3.0));
print("m4 translationFromVec: " + moveBy.equals(Matrix4f::translation(1.0, 2.0, 3.0)));
print("m4 scaleUniform: " + Matrix4f::scaleUniform(2.0).equals(Matrix4f::scale(2.0, 2.0, 2.0)));
print("m4 scaleFromVec: " + Matrix4f::scaleFromVec(new Vec3f(1.0, 2.0, 3.0)).equals(Matrix4f::scale(1.0, 2.0, 3.0)));
Vec3f moved = moveBy.transformPoint(new Vec3f(1.0, 1.0, 1.0));
print("m4 moved point is (2, 3, 4): " + (moved.x == 2.0 && moved.y == 3.0 && moved.z == 4.0));

// Quaternion.normalize and inverse of a zero quaternion give the identity.
Quaternion zero = new Quaternion(0.0, 0.0, 0.0, 0.0);
print("q zero normalize is identity: " + zero.normalize().equals(Quaternion::identity()));
print("q zero inverse is identity: " + zero.inverse().equals(Quaternion::identity()));

// Quaternion.fromEulerAnglesVec and both parallel branches of fromToRotation.
print("q fromEulerAnglesVec(0, 0, 0) is identity: " +
      Quaternion::fromEulerAnglesVec(new Vec3f(0.0, 0.0, 0.0)).equals(Quaternion::identity()));
print("q fromToRotation, same direction, is identity: " +
      Quaternion::fromToRotation(new Vec3f(1.0, 0.0, 0.0), new Vec3f(2.0, 0.0, 0.0)).equals(Quaternion::identity()));
Quaternion halfTurn = Quaternion::fromToRotation(new Vec3f(1.0, 0.0, 0.0), new Vec3f(-1.0, 0.0, 0.0));
Vec3f turned = halfTurn.rotate(new Vec3f(1.0, 0.0, 0.0));
print("q fromToRotation, opposite direction, turns x to -x: " + (turned.x < -0.999 && turned.x > -1.001));
float halfTurnAngle = halfTurn.getAngle();
print("q half turn angle is pi: " + (halfTurnAngle > 3.141 && halfTurnAngle < 3.142));

// Quaternion.getAngle declares a local `w` that shadows the field: it
// clamps the local and leaves the field (MYT-631: not a change of `this`,
// so it can be called on a final variable).
Quaternion outOfRange = new Quaternion(0.0, 0.0, 0.0, -2.0);
float clampedAngle = outOfRange.getAngle();
print("q getAngle clamps w: " + (clampedAngle > 6.283 && clampedAngle < 6.284));
print("q getAngle leaves the field: " + (outOfRange.w == -2.0));
final Quaternion fixedIdentity = Quaternion::identity();
print("q getAngle on a final variable: " + (fixedIdentity.getAngle() == 0.0));

// Expected output:
// m3 singular inverse is identity: true
// m3 inverse times m is identity: true
// m4 singular inverse is identity: true
// m4 translationFromVec: true
// m4 scaleUniform: true
// m4 scaleFromVec: true
// m4 moved point is (2, 3, 4): true
// q zero normalize is identity: true
// q zero inverse is identity: true
// q fromEulerAnglesVec(0, 0, 0) is identity: true
// q fromToRotation, same direction, is identity: true
// q fromToRotation, opposite direction, turns x to -x: true
// q half turn angle is pi: true
// q getAngle clamps w: true
// q getAngle leaves the field: true
// q getAngle on a final variable: true
