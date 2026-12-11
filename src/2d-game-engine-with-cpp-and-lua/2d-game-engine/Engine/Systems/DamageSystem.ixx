export module Engine:Systems.DamageSystem;
import std;
import :ECS;
import :Components;
import :EventBus;
import :Events;
import :Log;

export namespace Engine
{
	class DamageSystem : public System
	{
	public:
		DamageSystem(Registry& registry)
			: registry(registry)
		{
			RequireComponent<BoxColliderComponent>();
		}

		void SubscribeToEvents(EventBus& eventBus)
		{
			eventBus.SubscribeToEvent<CollisionEvent>(this, &DamageSystem::OnCollision);
		}

		void Update(EventBus& eventBus)
		{
			// The DamageSystem doesn't need to do anything in the Update loop for now.
			// It reacts to collision events instead.
		}

	private:
		void OnProjectileHitsPlayer(Entity projectile, Entity player)
		{
			auto projectileComponent = registry.GetComponent<ProjectileComponent>(projectile);
			if (projectileComponent.IsFriendly)
				return;

			auto& healthComponent = registry.GetComponent<HealthComponent>(player);
			healthComponent.HealthPercentage -= projectileComponent.HitPercentDamage;

			if (healthComponent.HealthPercentage <= 0)
				registry.KillEntity(player);
			registry.KillEntity(projectile);
		}

		void OnProjectileHitsEnemy(Entity projectile, Entity enemy)
		{
			auto projectileComponent = registry.GetComponent<ProjectileComponent>(projectile);
			if (not projectileComponent.IsFriendly)
				return;

			auto& healthComponent = registry.GetComponent<HealthComponent>(enemy);
			healthComponent.HealthPercentage -= projectileComponent.HitPercentDamage;

			if (healthComponent.HealthPercentage <= 0)
				registry.KillEntity(enemy);
			registry.KillEntity(projectile);
		}

		void OnCollision(const CollisionEvent& event)
		{
			auto entityA = event.entityA;
			auto entityB = event.entityB;

			if (registry.EntityBelongsToGroup(entityA, "projectiles") and registry.EntityHasTag(entityB, "player"))
				OnProjectileHitsPlayer(entityA, entityB);
			if (registry.EntityBelongsToGroup(entityB, "projectiles") and registry.EntityHasTag(entityA, "player"))
				OnProjectileHitsPlayer(entityB, entityA);

			if (registry.EntityBelongsToGroup(entityA, "projectiles") and registry.EntityBelongsToGroup(entityB, "enemies"))
				OnProjectileHitsEnemy(entityA, entityB);
			if (registry.EntityBelongsToGroup(entityB, "projectiles") and registry.EntityBelongsToGroup(entityA, "enemies"))
				OnProjectileHitsEnemy(entityB, entityA);

			Log::Info("DamageSystem received collision event between entities {} and {}", entityA.GetId(), entityB.GetId());
			//registry.KillEntity(entityA);
			//registry.KillEntity(entityB);
		}
		Registry& registry;
	};
}
