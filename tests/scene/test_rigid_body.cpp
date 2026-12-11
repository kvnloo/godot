/**************************************************************************/
/*  test_rigid_body.cpp                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_rigid_body)

#include "scene/2d/physics/collision_shape_2d.h"
#include "scene/2d/physics/rigid_body_2d.h"
#include "scene/3d/physics/collision_shape_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "scene/resources/2d/circle_shape_2d.h"
#include "scene/resources/3d/sphere_shape_3d.h"
#include "servers/physics_2d/physics_server_2d.h"
#include "servers/physics_3d/physics_server_3d.h"

namespace TestRigidBody {

// A body spinning in place with its only shape offset from the origin has its
// center of mass at the shape, which does not move.
static constexpr real_t SHAPE_OFFSET = 10.0;
static constexpr real_t SPIN = 2.0;

#ifndef PHYSICS_2D_DISABLED
TEST_CASE("[SceneTree][RigidBody2D] Velocity at the center of mass is zero for a spinning body with an offset shape") {
	for (const RigidBody2D::CenterOfMassMode mode : { RigidBody2D::CENTER_OF_MASS_MODE_AUTO, RigidBody2D::CENTER_OF_MASS_MODE_CUSTOM }) {
		RigidBody2D *body = memnew(RigidBody2D);
		body->set_gravity_scale(0);
		if (mode == RigidBody2D::CENTER_OF_MASS_MODE_CUSTOM) {
			body->set_center_of_mass_mode(mode);
			body->set_center_of_mass(Vector2(SHAPE_OFFSET, 0));
		}
		CollisionShape2D *shape = memnew(CollisionShape2D);
		Ref<CircleShape2D> circle;
		circle.instantiate();
		circle->set_radius(1);
		shape->set_shape(circle);
		shape->set_position(Vector2(SHAPE_OFFSET, 0));
		body->add_child(shape);
		SceneTree::get_singleton()->get_root()->add_child(body);
		body->set_angular_velocity(SPIN);

		PhysicsServer2D::get_singleton()->step(1.0 / 60.0);
		PhysicsServer2D::get_singleton()->flush_queries();

		const Vector2 com = body->to_global(Vector2(SHAPE_OFFSET, 0));
		CHECK(body->get_velocity_at_position(com).length() == doctest::Approx(0).epsilon(0.01).scale(1));
		CHECK(body->get_velocity_at_local_position(com - body->get_global_position()).length() == doctest::Approx(0).epsilon(0.01).scale(1));
		// Spinning about the origin moves the origin at SPIN * SHAPE_OFFSET.
		CHECK(body->get_velocity_at_position(body->get_global_position()).length() == doctest::Approx(Math::abs(body->get_angular_velocity()) * SHAPE_OFFSET).epsilon(0.01));
		if (mode == RigidBody2D::CENTER_OF_MASS_MODE_AUTO) {
			// The property stays user-controlled.
			CHECK(body->get_center_of_mass() == Vector2());
		}

		memdelete(body);
	}
}
#endif // PHYSICS_2D_DISABLED

#ifndef PHYSICS_3D_DISABLED
TEST_CASE("[SceneTree][RigidBody3D] Velocity at the center of mass is zero for a spinning body with an offset shape") {
	for (const RigidBody3D::CenterOfMassMode mode : { RigidBody3D::CENTER_OF_MASS_MODE_AUTO, RigidBody3D::CENTER_OF_MASS_MODE_CUSTOM }) {
		RigidBody3D *body = memnew(RigidBody3D);
		body->set_gravity_scale(0);
		if (mode == RigidBody3D::CENTER_OF_MASS_MODE_CUSTOM) {
			body->set_center_of_mass_mode(mode);
			body->set_center_of_mass(Vector3(SHAPE_OFFSET, 0, 0));
		}
		CollisionShape3D *shape = memnew(CollisionShape3D);
		Ref<SphereShape3D> sphere;
		sphere.instantiate();
		shape->set_shape(sphere);
		shape->set_position(Vector3(SHAPE_OFFSET, 0, 0));
		body->add_child(shape);
		SceneTree::get_singleton()->get_root()->add_child(body);
		body->set_angular_velocity(Vector3(0, 0, SPIN));

		PhysicsServer3D::get_singleton()->step(1.0 / 60.0);
		PhysicsServer3D::get_singleton()->flush_queries();

		const Vector3 com = body->to_global(Vector3(SHAPE_OFFSET, 0, 0));
		CHECK(body->get_velocity_at_position(com).length() == doctest::Approx(0).epsilon(0.01).scale(1));
		CHECK(body->get_velocity_at_local_position(com - body->get_global_position()).length() == doctest::Approx(0).epsilon(0.01).scale(1));
		CHECK(body->get_velocity_at_position(body->get_global_position()).length() == doctest::Approx(body->get_angular_velocity().length() * SHAPE_OFFSET).epsilon(0.01));
		if (mode == RigidBody3D::CENTER_OF_MASS_MODE_AUTO) {
			CHECK(body->get_center_of_mass() == Vector3());
		}

		memdelete(body);
	}
}
#endif // PHYSICS_3D_DISABLED

} // namespace TestRigidBody
