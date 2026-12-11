#pragma once

#include <string>

#include "AmberTools/Eventing/Event.h"

namespace AmberEditor::Settings
{
	class EditorSettings
	{
	public:
		template<typename T>
		class Property
		{
		public:
			Property(T p_value) :
			m_value(p_value)
			{
			}

			AmberTools::Eventing::Event<T> ValueChangedEvent;

			inline T& operator=(T p_value)
			{
				Set(p_value);
				return m_value;
			}

			inline void Set(T p_value)
			{
				m_value = p_value;
				ValueChangedEvent.Invoke(m_value);
			}

			inline operator T()
			{
				return m_value;
			}

			inline T Get() const
			{
				return m_value;
			}

		private:
			T m_value;
		};

		EditorSettings() = delete;

		static void Save();
		static void Load();

		// TODO: Display geometry bounds based on the CModelRenderer frustum bounding mode and add an option to draw them when actor is not selected.
		inline static Property<bool> SHOW_GEOMETRY_BOUNDS = { false };
		inline static Property<bool> SHOW_GEOMETRY_ALIGNED_BOUNDING_BOX = { false };
		inline static Property<bool> SHOW_GEOMETRY_ORIENTED_BOUNDING_BOX = { false };
		inline static Property<bool> SHOW_LIGHT_BOUNDS = { false };
		inline static Property<bool> SHOW_GEOMETRY_FRUSTUM_CULLING_IN_SCENE_VIEW = { false };
		inline static Property<bool> SHOW_LIGHT_FRUSTUM_CULLING_IN_SCENE_VIEW = { false };
		inline static Property<float> LIGHT_BILLBOARD_SCALE = { 0.5f };
		inline static Property<float> TRANSLATION_SNAP_UNIT = { 1.0f };
		inline static Property<float> ROTATION_SNAP_UNIT = { 15.0f };
		inline static Property<float> SCALING_SNAP_UNIT = { 1.0f };
		inline static Property<std::string> LATEST_LAYOUT = { "" };
	};
}
