export module Engine:ECS.Registry;
import std;
import :Log;
import :ECS.Component;
import :ECS.System;
import :ECS.Entity;
import :ECS.Pool;

export namespace Engine
{
	class Registry
	{
	public:
		// Entity management
		auto CreateEntity() -> Entity
		{
			auto entityId =
				[this] -> std::uint64_t
				{
					// If there are any free IDs, reuse them; otherwise, create a new ID.
					if (freeIds.empty())
					{
						auto id = numEntities++;
						if (id >= entityComponentSignatures.size())
							entityComponentSignatures.resize(id + 1);
						return id;
					}
					else
					{
						auto id = freeIds.front();
						freeIds.pop_front();
						return id;
					}
				}();
			
			auto entity = Entity{ entityId };
			entitiesToBeAdded.insert(entity);
			Log::Info("Created entity with ID: {}", entityId);

			return entity;
		}

		void KillEntity(Entity entity)
		{
			entitiesToBeKilled.insert(entity);
			Log::Info("Killed entity with ID: {}", entity.GetId());
		}

		// Tag management
		auto TagEntity(this auto&& self, Entity entity, const std::string& tag) -> decltype(self)
		try
		{
			self.entityPerTag.emplace(tag, entity);
			self.tagPerEntity.emplace(entity.GetId(), tag);
			return self;
		}
		catch (const std::exception& e)
		{
			Log::Error("Failed to tag entity with ID {}: {}", entity.GetId(), e.what());
			throw;
		}

		[[nodiscard]]
		auto EntityHasTag(Entity entity, const std::string& tag) const -> bool
		try
		{
			auto iterator = tagPerEntity.find(entity.GetId());
			if (iterator == tagPerEntity.end())
				return false;
			return iterator->second == tag;
		}
		catch (const std::exception& e)
		{
			Log::Error("Failed to check tag for entity with ID {}: {}", entity.GetId(), e.what());
			throw;
		}

		[[nodiscard]]
		auto GetEntityByTag(const std::string& tag) const -> Entity
		try
		{
			return entityPerTag.at(tag);
		}
		catch (const std::exception& e)
		{
			Log::Error("Failed to get entity by tag {}: {}", tag, e.what());
			throw;
		}

		[[nodiscard]]
		auto TryGetEntityByTag(const std::string& tag) const noexcept -> std::optional<Entity>
		try
		{
			if (entityPerTag.contains(tag))
				return entityPerTag.at(tag);
			return std::nullopt;
		}
		catch (const std::exception& e)
		{
			Log::Error("Failed to try get entity by tag {}: {}", tag, e.what());
			return std::nullopt;
		}

		auto RemoveEntityTag(this auto&& self, Entity entity) -> decltype(self)
		try
		{
			auto taggedEntity = self.tagPerEntity.find(entity.GetId());
			if (taggedEntity != self.tagPerEntity.end())
			{
				auto tag = taggedEntity->second;
				self.entityPerTag.erase(tag);
				self.tagPerEntity.erase(taggedEntity);
			}
			return self;
		}
		catch (const std::exception& e)
		{
			Log::Error("Failed to remove tag for entity with ID {}: {}", entity.GetId(), e.what());
			throw;
		}

		// Group management
		auto GroupEntity(this auto&& self, Entity entity, const std::string& group) -> decltype(self)
		try
		{
			self.entitiesPerGroup.emplace(group, std::set<Entity>{});
			self.entitiesPerGroup[group].emplace(entity);
			self.groupPerEntity.emplace(entity.GetId(), group);

			return self;
		}
		catch(const std::exception& e)
		{
			Log::Error("Failed to group entity with ID {}: {}", entity.GetId(), e.what());
			throw;
		}

		[[nodiscard]]
		auto EntityBelongsToGroup(Entity entity, const std::string& group) const -> bool
		try
		{
			return entitiesPerGroup.contains(group) and entitiesPerGroup.at(group).contains(entity);
		}
		catch(const std::exception& e)
		{
			Log::Error("Failed to check if entity with ID {} belongs to group {}: {}", entity.GetId(), group, e.what());
			throw;
		}

		[[nodiscard]]
		auto GetEntitiesByGroup(const std::string& group) const -> std::vector<Entity>
		try
		{
			if (not entitiesPerGroup.contains(group))
				return {};
			auto& setOfEntities = entitiesPerGroup.at(group);
			return std::vector<Entity>{ setOfEntities.begin(), setOfEntities.end() };
		}
		catch(const std::exception& e)
		{
			Log::Error("Failed to get entities by group {}: {}", group, e.what());
			throw;
		}

		void RemoveEntityGroup(Entity entity)
		try
		{
			// if in group, remove entity from group management
			auto groupedEntity = groupPerEntity.find(entity.GetId());
			if (groupedEntity == groupPerEntity.end())
				return;

			auto group = entitiesPerGroup.find(groupedEntity->second);
			if (group != entitiesPerGroup.end())
				if (auto entityInGroup = group->second.find(entity); entityInGroup != group->second.end())
					group->second.erase(entityInGroup);
			groupPerEntity.erase(groupedEntity);
		}
		catch(const std::exception& e)
		{
			Log::Error("Failed to remove entity with ID {} from its group: {}", entity.GetId(), e.what());
			throw;
		}

		// Add or remove entities after the update loop to avoid modifying collections while iterating
		void Update()
		{
			for (auto entity : entitiesToBeAdded)
				AddEntityToSystems(entity);
			entitiesToBeAdded.clear();

			// process entities to be killed
			for (auto entity : entitiesToBeKilled)
			{
				RemoveEntityFromSystems(entity);
				entityComponentSignatures[entity.GetId()].reset();
				// make the id free for reuse
				freeIds.push_back(entity.GetId());

				// Remove any traces of that entity entity from the tag and group management
				RemoveEntityTag(entity);
				RemoveEntityGroup(entity);
			}
			entitiesToBeKilled.clear();
		}

		auto AddComponent(Entity entity, auto&& component) -> Registry&
		{
			using TComponent = std::remove_cvref_t<decltype(component)>;
			auto componentId = Component<TComponent>::GetId();
			if (componentId >= componentPools.size())
				componentPools.resize(componentId + 1, nullptr);
			if (not componentPools[componentId])
				componentPools[componentId] = std::make_shared<Pool<TComponent>>();

			auto componentPool = std::static_pointer_cast<Pool<TComponent>>(componentPools[componentId]);
			auto entityId = entity.GetId();
			if (entityId >= componentPool->GetSize())
				componentPool->Resize(numEntities);

			componentPool->Set(entityId, std::forward<decltype(component)>(component));
			entityComponentSignatures[entityId].set(componentId);
			return *this;
		}

		template<typename T>
		void RemoveComponent(Entity entity)
		{
			auto componentId = Component<T>::GetId();
			auto entityId = entity.GetId();
			entityComponentSignatures[entityId].set(componentId, false); //.reset(componentId) also works;
		}

		template<typename T>
		[[nodiscard]]
		auto HasComponent(Entity entity) const -> bool
		{
			auto componentId = Component<T>::GetId();
			auto entityId = entity.GetId();
			return entityComponentSignatures[entityId].test(componentId);
		}

		template<typename T>
		[[nodiscard]]
		auto GetComponent(Entity entity) const -> T&
		{
			auto componentId = Component<T>::GetId();
			auto entityId = entity.GetId();
			return std::static_pointer_cast<Pool<T>>(componentPools[componentId])->Get(entityId);
		}

		auto AddSystem(auto&& system) -> Registry&
		{
			using TSystem = std::remove_cvref_t<decltype(system)>;
			systems[typeid(TSystem)] = std::make_shared<TSystem>(std::forward<decltype(system)>(system));
			// Course code uses an unnecessarily verbose way
			//systems.insert(std::make_pair(typeid(TSystem), newSystem));
			return *this;
		}
		
		template<typename TSystem>
		void RemoveSystem(TSystem&& system)
		{
			systems.erase(typeid(TSystem));
		}

		template<typename TSystem>
		[[nodiscard]]
		auto HasSystem() const -> bool
		{
			return systems.contains(typeid(TSystem));
		}

		template<typename TSystem>
		[[nodiscard]]
		auto GetSystem() -> TSystem&
		{
			if (not HasSystem<TSystem>())
				throw std::runtime_error{ "System not found" };
			//return *static_cast<TSystem*>(systems.find(typeid(TSystem))->second);
			return *static_cast<TSystem*>(systems[typeid(TSystem)].get());
		}

		void AddEntityToSystems(Entity entity)
		{
			auto entitySignature = entityComponentSignatures[entity.GetId()];
			for (auto& [_, system] : systems)
			{
				auto systemSignature = system->GetSignature();
				auto isInterested = (entitySignature & systemSignature) == systemSignature;
				if (isInterested)
					system->AddEntity(entity);
			}
		}

		void RemoveEntityFromSystems(Entity entity)
		{
			for (auto& [_, system] : systems)
				system->RemoveEntity(entity);
		}

	private:
		unsigned numEntities = 0;
		std::vector<std::shared_ptr<IPool>> componentPools{};
		std::vector<Signature> entityComponentSignatures{};
		std::unordered_map<std::type_index, std::shared_ptr<System>> systems{};

		std::set<Entity> entitiesToBeAdded{};
		std::set<Entity> entitiesToBeKilled{};

		// Entity tags (one tag name per entity)
		std::unordered_map<std::string, Entity> entityPerTag{};
		std::unordered_map<std::uint64_t, std::string> tagPerEntity{};

		// Entity groups (a set of entities per group name)
		std::unordered_map<std::string, std::set<Entity>> entitiesPerGroup{};
		std::unordered_map<std::uint64_t, std::string> groupPerEntity{};

		std::deque<std::uint64_t> freeIds{};
	};
}
