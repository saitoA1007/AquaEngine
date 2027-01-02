#include "pch.h"
#include "Collision/Collider.h"
#include "Collision/CollisionManager.h"

using namespace GameEngine;

CollisionManager* Collider::sCollisionManager = nullptr;

Collider::Collider() {
	// 登録する
	if (sCollisionManager) {
		sCollisionManager->AddCollider(this);
	}
}

Collider::~Collider() {
	// 登録を解除する
	if (sCollisionManager) {
		sCollisionManager->RemoveCollider(this);
	}
}