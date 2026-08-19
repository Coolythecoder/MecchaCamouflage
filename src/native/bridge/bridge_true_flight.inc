    // True Flight is driven through Mover's own input command.  This code never
    // teleports the pawn, changes collision, patches a movement-speed clamp, or
    // invokes the game's legacy SetMovementMode(Server) RPC.
    constexpr std::uint64_t TrueFlightHeartbeatLeaseMs = 3500;
    constexpr std::uint64_t TrueFlightRemoteConfirmationLeaseMs = 3500;
    constexpr UINT TrueFlightMaintenanceIntervalMs = 250;
    constexpr int TrueFlightMinimumRestoreInputFrames = 3;
    constexpr UINT TrueFlightCommittedCompletionGraceMs = 250;
    constexpr int TrueFlightFNameSize = 8;
    constexpr int TrueFlightDefaultInputSize = 128;
    constexpr int TrueFlightNetworkPhysicsDataSize = 0x28;
    constexpr int TrueFlightNetworkPhysicsMoverInputsSize = 0x38;
    constexpr int TrueFlightNetworkPhysicsMoverStateSize = 0xA0;
    constexpr int TrueFlightRewindHistorySize = 0x30;

    struct TrueFlightFName
    {
        std::uint32_t comparison_index{0};
        std::uint32_t number{0};
    };
    static_assert(sizeof(TrueFlightFName) == TrueFlightFNameSize, "supported FName layout changed");

    struct TrueFlightArrayHeader
    {
        std::uintptr_t data{0};
        int num{0};
        int max{0};
    };
    static_assert(sizeof(TrueFlightArrayHeader) == 16, "TArray header layout changed");

    struct TrueFlightSharedPointer
    {
        std::uintptr_t object{0};
        std::uintptr_t controller{0};
    };
    static_assert(sizeof(TrueFlightSharedPointer) == 16, "TSharedPtr layout changed");

    // UE 5.6 Chaos::TDataRewindHistory<T>. The non-reflected header is never
    // trusted on shape alone: every use also validates its vtable, redundant
    // frame counts, ring index, typed entry stride, and entry contents.
    struct TrueFlightRewindHistoryHeader
    {
        std::uintptr_t vtable{0};
        std::uint8_t is_local_history{0};
        std::uint8_t incremental{0};
        std::uint8_t padding[6]{};
        TrueFlightArrayHeader data_history{};
        int latest_frame{-1};
        int current_frame{0};
        int current_index{0};
        int num_frames{0};
    };
    static_assert(sizeof(TrueFlightRewindHistoryHeader) == TrueFlightRewindHistorySize,
                  "UE 5.6 TDataRewindHistory header layout changed");
    static_assert(offsetof(TrueFlightRewindHistoryHeader, data_history) == 0x10,
                  "UE 5.6 TDataRewindHistory TArray offset changed");

    struct TrueFlightNetworkPhysicsProxyHeader
    {
        std::uintptr_t history{0};
        std::uintptr_t owner{0};
        std::uint8_t delta_serialization_issue{0};
        std::uint8_t padding[7]{};
    };
    static_assert(sizeof(TrueFlightNetworkPhysicsProxyHeader) == 0x18,
                  "FNetworkPhysicsRewindDataProxy layout changed");

    struct TrueFlightResolvedObjects
    {
        std::uintptr_t world{0};
        std::uintptr_t controller{0};
        std::uintptr_t pawn{0};
        std::uintptr_t mover{0};
    };

    struct TrueFlightRuntime
    {
        Reflection reflection{};
        bool reflection_ready{false};
        std::uintptr_t engine{0};
        std::uintptr_t player_pawn_base_class{0};
        int game_viewport_offset{-1};
        int viewport_world_offset{-1};
        int world_game_instance_offset{-1};
        int game_instance_local_players_offset{-1};
        int player_controller_offset{-1};
        int controller_pawn_offset{-1};

        bool enabled{false};
        bool restoring{false};
        bool waiting_for_pawn{false};
        bool schema_valid{false};
        bool input_schema_valid{false};
        bool move_ment_schema_valid{false};
        bool fname_conversion_schema_valid{false};
        bool network_backend_ready{false};
        bool network_backend_schema_valid{false};
        bool network_payload_schema_valid{false};
        bool network_component_vtable_hook_installed{false};
        bool network_session_schema_valid{false};
        bool network_session_detected{false};
        bool pawn_vtable_hook_installed{false};
        bool default_input_valid{false};
        bool original_name_valid{false};
        bool flying_name_valid{false};
        bool observed_name_valid{false};
        bool restore_confirmed{true};
        bool restore_unconfirmed{false};
        bool location_valid{false};
        bool velocity_valid{false};
        bool has_authority_available{false};
        bool has_authority{false};
        bool locally_controlled_available{false};
        bool locally_controlled{false};
        bool player_id_available{false};
        bool local_role_available{false};
        bool remote_role_available{false};
        bool observed_pawns_schema_valid{false};
        bool observed_scan_complete{false};
        bool observed_player_array_schema_valid{false};

        std::uintptr_t world{0};
        std::uintptr_t controller{0};
        std::uintptr_t pawn{0};
        std::uintptr_t mover{0};
        std::uintptr_t network_backend{0};
        std::uintptr_t network_physics_component{0};
        std::uintptr_t net_driver{0};
        std::uintptr_t net_driver_class{0};
        std::uintptr_t on_produce_input_function{0};
        std::uintptr_t movement_function{0};
        std::uintptr_t server_receive_input_data_function{0};
        std::uintptr_t on_rep_set_replicated_inputs_function{0};
        std::uintptr_t on_rep_set_replicated_states_function{0};
        std::uintptr_t get_mode_name_function{0};
        std::uintptr_t get_location_function{0};
        std::uintptr_t get_velocity_function{0};
        std::uintptr_t default_input_vtable{0};
        std::uintptr_t player_state{0};

        int on_produce_params_size{0};
        int input_cmd_offset{-1};
        int return_cmd_offset{-1};
        int input_collection_offset{-1};
        int suggested_mode_offset{-1};
        int move_input_offset{-1};
        int movement_params_size{0};
        int server_receive_input_params_size{0};
        std::uintptr_t backend_liaison_property{0};
        std::uintptr_t backend_network_component_property{0};
        std::uintptr_t world_net_driver_property{0};
        std::uintptr_t replicated_inputs_property{0};
        std::uintptr_t replicated_remote_inputs_property{0};
        std::uintptr_t replicated_states_property{0};
        std::uintptr_t mover_input_cmd_context_struct{0};
        std::uintptr_t mover_data_collection_struct{0};
        std::uintptr_t network_physics_data_struct{0};
        std::uintptr_t network_physics_mover_inputs_struct{0};
        std::uintptr_t network_physics_mover_state_struct{0};
        std::uintptr_t mover_sync_state_struct{0};
        std::uintptr_t movement_x_property{0};
        std::uintptr_t movement_y_property{0};
        std::uintptr_t movement_z_property{0};
        int network_data_server_frame_offset{-1};
        int network_data_local_frame_offset{-1};
        int network_input_context_offset{-1};
        int network_state_sync_context_offset{-1};
        int network_state_mode_offset{-1};
        int network_input_entry_size{-1};
        int network_state_entry_size{-1};

        TrueFlightFName original_name{};
        TrueFlightFName flying_name{};
        TrueFlightFName observed_name{};
        sdk::FVector location{};
        sdk::FVector velocity{};
        int player_id{-1};
        std::uint8_t local_role{0};
        std::uint8_t remote_role{0};
        std::string player_name{};
        std::string has_authority_source{"unavailable"};
        std::string network_backend_kind{};
        std::string observed_pawns_json{"[]"};
        int observed_pawns_count{0};
        int observed_scan_cursor{0};
        int observed_scan_total{0};
        int observed_player_array_count{0};
        std::uintptr_t observed_scan_level{0};
        std::vector<std::uintptr_t> observed_pawn_candidates{};
        std::unordered_map<std::uintptr_t, bool> observed_pawn_class_cache{};

        std::uint64_t heartbeat_tick_ms{0};
        std::uint64_t restore_started_tick_ms{0};
        std::uint64_t patched_input_frames{0};
        std::uint64_t patched_flying_frames{0};
        std::uint64_t patched_restore_frames{0};
        std::uint64_t movement_calls{0};
        std::uint64_t zero_movement_calls{0};
        std::uint64_t rejected_input_frames{0};
        std::uint64_t observed_pawns_sample_tick_ms{0};
        std::uint64_t observed_scan_completed_tick_ms{0};
        UINT_PTR maintenance_timer{0};
        std::string last_error{};
        std::string last_restore_reason{};
    };

    TrueFlightRuntime g_true_flight{};

    auto true_flight_publish_network_backend_truth(const TrueFlightRuntime& state) noexcept -> void
    {
        g_true_flight_network_backend_ready.store(state.network_backend_ready,
                                                   std::memory_order_release);
        g_true_flight_network_backend_schema_valid.store(
            state.network_backend_schema_valid,
            std::memory_order_release);
        g_true_flight_network_payload_schema_valid.store(
            state.network_payload_schema_valid,
            std::memory_order_release);
    }

    auto true_flight_reset_network_transport_evidence() noexcept -> void
    {
        g_true_flight_flying_input_patched.store(false, std::memory_order_release);
        g_true_flight_network_transport_observed.store(false, std::memory_order_release);
        g_true_flight_server_input_correction_observed.store(false,
                                                              std::memory_order_release);
        g_true_flight_server_reply_observed.store(false, std::memory_order_release);
        g_true_flight_exact_flying_input_submitted.store(false,
                                                          std::memory_order_release);
        g_true_flight_remote_server_mode_confirmed.store(false,
                                                          std::memory_order_release);
        g_true_flight_outbound_flying_server_frame.store(-1,
                                                          std::memory_order_release);
        g_true_flight_authoritative_flying_server_frame.store(
            -1,
            std::memory_order_release);
        g_true_flight_authoritative_confirmation_tick_ms.store(
            0,
            std::memory_order_release);
        g_true_flight_server_receive_input_calls.store(0, std::memory_order_release);
        g_true_flight_on_rep_inputs_calls.store(0, std::memory_order_release);
        g_true_flight_on_rep_states_calls.store(0, std::memory_order_release);
    }

    auto true_flight_fname_text(TrueFlightRuntime& state, const TrueFlightFName& name) -> std::string
    {
        return state.reflection_ready ? state.reflection.names.resolve(name.comparison_index) : std::string{};
    }

    auto true_flight_fname_valid(TrueFlightRuntime& state,
                                 const TrueFlightFName& name,
                                 std::string* resolved = nullptr) -> bool
    {
        const auto text = true_flight_fname_text(state, name);
        if (resolved)
        {
            *resolved = text;
        }
        return !text.empty() && name.number < 1'000'000U;
    }

    auto true_flight_fname_storage_valid(const TrueFlightRuntime& state,
                                         const TrueFlightFName& name) noexcept -> bool
    {
        return state.reflection_ready && name.number < 1'000'000U &&
               state.reflection.names.valid_entry(name.comparison_index);
    }

    auto true_flight_find_property(Reflection& ref,
                                   std::uintptr_t structure,
                                   const char* property_name) -> std::uintptr_t
    {
        for (int depth = 0; structure && depth < 32; ++depth)
        {
            if (const auto property = ref.find_property(structure, property_name))
            {
                return property;
            }
            structure = safe_read<std::uintptr_t>(structure + OffSuperStruct);
        }
        return 0;
    }

    auto true_flight_find_script_struct(Reflection& ref,
                                        const char* object_name,
                                        const char* exact_path) -> std::uintptr_t
    {
        const auto expected_path = lower_copy(exact_path ? exact_path : "");
        std::uintptr_t found = 0;
        ref.for_each_object([&](std::uintptr_t object) {
            if (ref.object_name(object) != (object_name ? object_name : "") ||
                lower_copy(ref.class_name(object)) != "scriptstruct" ||
                lower_copy(ref.object_path(object)) != expected_path)
            {
                return false;
            }
            found = object;
            return true;
        });
        return found;
    }

    auto true_flight_property_class_name(Reflection& ref,
                                         std::uintptr_t property) -> std::string
    {
        const auto field_class = property ? safe_read<std::uintptr_t>(property + 0x08) : 0;
        return field_class
                   ? ref.names.resolve(safe_read<std::uint32_t>(field_class, 0))
                   : std::string{};
    }

    auto true_flight_property_fits(std::uintptr_t property, int container_size, int required_size) -> bool
    {
        const int offset = prop_offset(property);
        const int element_size = prop_element_size(property);
        return property && offset >= 0 && required_size > 0 && element_size == required_size &&
               safe_read<int>(property + 0x30, 0) == 1 &&
               offset <= container_size - required_size;
    }

    auto true_flight_property_is_parameter(std::uintptr_t property) -> bool
    {
        return property && (safe_read<std::uint64_t>(property + 0x38, 0) & CPFParm) != 0;
    }

    auto true_flight_property_is_input(std::uintptr_t property) -> bool
    {
        return property && runtime_contract::true_flight_parameter_direction_valid(
                               safe_read<std::uint64_t>(property + 0x38, 0),
                               runtime_contract::TrueFlightParameterDirection::Input);
    }

    auto true_flight_property_is_output(std::uintptr_t property) -> bool
    {
        return property && runtime_contract::true_flight_parameter_direction_valid(
                               safe_read<std::uint64_t>(property + 0x38, 0),
                               runtime_contract::TrueFlightParameterDirection::Output);
    }

    auto true_flight_property_is_return(std::uintptr_t property) -> bool
    {
        return property && runtime_contract::true_flight_parameter_direction_valid(
                               safe_read<std::uint64_t>(property + 0x38, 0),
                               runtime_contract::TrueFlightParameterDirection::Return);
    }

    struct TrueFlightParameterLayout
    {
        int count{0};
        int raw_end{0};
        bool valid{true};
    };

    auto true_flight_parameter_layout(std::uintptr_t function) -> TrueFlightParameterLayout
    {
        TrueFlightParameterLayout layout{};
        auto property = function ? safe_read<std::uintptr_t>(function + OffChildProperties) : 0;
        int visited = 0;
        while (property && visited < 256)
        {
            ++visited;
            if (!true_flight_property_is_parameter(property))
            {
                const auto next = safe_read<std::uintptr_t>(property + OffFFieldNext);
                if (next == property)
                {
                    layout.valid = false;
                    return layout;
                }
                property = next;
                continue;
            }
            const int offset = prop_offset(property);
            const int element_size = prop_element_size(property);
            const int array_dim = safe_read<int>(property + 0x30, 1);
            const auto byte_count = static_cast<std::int64_t>(element_size) * array_dim;
            if (offset < 0 || element_size <= 0 || array_dim <= 0 || array_dim > 64 ||
                byte_count <= 0 || byte_count > 65536 || offset > 65536 - byte_count)
            {
                layout.valid = false;
                return layout;
            }
            ++layout.count;
            layout.raw_end = std::max(layout.raw_end,
                                      offset + static_cast<int>(byte_count));
            const auto next = safe_read<std::uintptr_t>(property + OffFFieldNext);
            if (next == property)
            {
                layout.valid = false;
                return layout;
            }
            property = next;
        }
        if (property)
        {
            layout.valid = false;
        }
        return layout;
    }

    auto true_flight_function_parameter_header(std::uintptr_t function,
                                               int expected_count,
                                               int expected_size,
                                               std::uint16_t expected_return_offset,
                                               int& parameter_size) -> bool
    {
        parameter_size = function
                             ? static_cast<int>(safe_read<std::uint16_t>(function + OffUFunctionParmsSize, 0))
                             : -1;
        return function && runtime_contract::true_flight_ufunction_header_valid(
                               safe_read<std::uint8_t>(function + OffUFunctionNumParms, 0),
                               static_cast<std::uint16_t>(parameter_size),
                               safe_read<std::uint16_t>(function + OffUFunctionReturnValueOffset,
                                                        UFunctionNoReturnValueOffset),
                               expected_count,
                               expected_size,
                               expected_return_offset);
    }

    auto true_flight_class_derives_from(Reflection& ref,
                                        std::uintptr_t object,
                                        const char* expected_fragment) -> bool
    {
        const auto expected = lower_copy(expected_fragment ? expected_fragment : "");
        for (auto cls = ref.class_ptr(object); cls; cls = safe_read<std::uintptr_t>(cls + OffSuperStruct))
        {
            if (contains_text(lower_copy(ref.object_name(cls)), expected.c_str()))
            {
                return true;
            }
        }
        return false;
    }

    auto true_flight_class_derives_from_class(Reflection& ref,
                                              std::uintptr_t object,
                                              std::uintptr_t expected_class) -> bool
    {
        for (auto cls = ref.class_ptr(object); cls; cls = safe_read<std::uintptr_t>(cls + OffSuperStruct))
        {
            if (cls == expected_class)
            {
                return true;
            }
        }
        return false;
    }

    auto true_flight_find_class_default_object(Reflection& ref, const char* class_name) -> std::uintptr_t
    {
        const auto cls = ref.find_class(class_name);
        if (!cls)
        {
            return 0;
        }
        std::uintptr_t found = 0;
        ref.for_each_object([&](std::uintptr_t object) {
            if (ref.class_ptr(object) == cls && ref.object_name_raw(object).rfind("Default__", 0) == 0)
            {
                found = object;
                return true;
            }
            return false;
        });
        return found;
    }

    auto true_flight_prepare_reflection(TrueFlightRuntime& state, std::string& failure) -> bool
    {
        if (state.reflection_ready)
        {
            return true;
        }
        if (!state.reflection.init(failure))
        {
            failure = "true_flight_reflection_failed:" + failure;
            return false;
        }
        state.engine = state.reflection.find_first_instance("GameEngine");
        state.player_pawn_base_class = state.reflection.find_class("BP_FirstPersonCharacter_Main_C");
        if (!state.player_pawn_base_class)
        {
            state.player_pawn_base_class = state.reflection.find_class("BP_FirstPersonCharacter_Main");
        }
        state.game_viewport_offset = state.reflection.resolve_property_offset("Engine", "GameViewport");
        state.viewport_world_offset = state.reflection.resolve_property_offset("GameViewportClient", "World");
        state.world_game_instance_offset = state.reflection.resolve_property_offset("World", "OwningGameInstance");
        state.game_instance_local_players_offset = state.reflection.resolve_property_offset("GameInstance", "LocalPlayers");
        state.player_controller_offset = state.reflection.resolve_property_offset("Player", "PlayerController");
        if (state.player_controller_offset < 0)
        {
            state.player_controller_offset = state.reflection.resolve_property_offset("LocalPlayer", "PlayerController");
        }
        state.controller_pawn_offset = state.reflection.resolve_property_offset("PlayerController", "AcknowledgedPawn");
        if (state.controller_pawn_offset < 0)
        {
            state.controller_pawn_offset = state.reflection.resolve_property_offset("Controller", "Pawn");
        }
        if (!live_uobject(state.engine) || state.game_viewport_offset < 0 || state.viewport_world_offset < 0 ||
            state.world_game_instance_offset < 0 || state.game_instance_local_players_offset < 0 ||
            state.player_controller_offset < 0 || state.controller_pawn_offset < 0)
        {
            failure = "true_flight_local_player_schema_unavailable";
            return false;
        }
        state.reflection_ready = true;
        return true;
    }

    auto true_flight_call_no_params_object(Reflection& ref,
                                           std::uintptr_t object,
                                           const char* function_name,
                                           const char* output_property_name,
                                           std::uintptr_t& value,
                                           std::string& failure) -> bool
    {
        value = 0;
        const auto function = ref.find_function(object, function_name);
        if (!function)
        {
            failure = std::string(function_name) + "_unavailable";
            return false;
        }
        int params_size = -1;
        const auto return_property = ref.find_property(function, output_property_name);
        const auto parameter_layout = true_flight_parameter_layout(function);
        if (!true_flight_function_parameter_header(function,
                                                   1,
                                                   static_cast<int>(sizeof(std::uintptr_t)),
                                                   UFunctionNoReturnValueOffset,
                                                   params_size) ||
            !parameter_layout.valid || parameter_layout.count != 1 || parameter_layout.raw_end != 8 ||
            !true_flight_property_is_output(return_property) || prop_offset(return_property) != 0 ||
            (lower_copy(true_flight_property_class_name(ref, return_property)) != "objectproperty" &&
             lower_copy(true_flight_property_class_name(ref, return_property)) != "objectptrproperty") ||
            !true_flight_property_fits(return_property, params_size, static_cast<int>(sizeof(std::uintptr_t))))
        {
            failure = std::string(function_name) + "_schema_invalid";
            return false;
        }
        std::vector<std::uint8_t> params(static_cast<std::size_t>(params_size), 0);
        if (!process_event(object, function, params.data(), failure))
        {
            failure = std::string(function_name) + "_call_failed:" + failure;
            return false;
        }
        value = safe_read<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(params.data() + prop_offset(return_property)));
        return true;
    }

    auto true_flight_is_supported_mover(Reflection& ref,
                                        std::uintptr_t mover) -> bool
    {
        if (!live_uobject_not_destroyed(mover))
        {
            return false;
        }
        const auto mover_component_class = ref.find_class("CharacterMoverComponent");
        return mover_component_class &&
               lower_copy(ref.object_path(mover_component_class)) ==
                   "/script/mover.charactermovercomponent" &&
               true_flight_class_derives_from_class(ref,
                                                    mover,
                                                    mover_component_class) &&
               ref.find_function(mover, "GetMovementModeName") &&
               ref.find_function(mover, "GetVelocity");
    }

    auto true_flight_resolve_character_mover(Reflection& ref,
                                             std::uintptr_t pawn,
                                             std::uintptr_t& mover,
                                             std::string& failure) -> bool
    {
        mover = call_no_params_return_object(ref, pawn, "GetMoverComponent");
        if (true_flight_is_supported_mover(ref, mover))
        {
            failure.clear();
            return true;
        }

        // Retained builds expose this Blueprint interface and return the same
        // native Mover component. Build 24779108 leaves the interface as an
        // intentional nullptr stub, so it is a compatibility fallback rather
        // than the primary resolver.
        std::string legacy_failure{};
        if (true_flight_call_no_params_object(ref,
                                              pawn,
                                              "GetCharacterMoverComp",
                                              "CharacterMoverComponent",
                                              mover,
                                              legacy_failure) &&
            true_flight_is_supported_mover(ref, mover))
        {
            failure.clear();
            return true;
        }

        mover = 0;
        failure = legacy_failure.empty()
                      ? "character_mover_component_unavailable"
                      : "character_mover_component_unavailable:" + legacy_failure;
        return false;
    }

    auto true_flight_resolve_objects(TrueFlightRuntime& state,
                                     TrueFlightResolvedObjects& out,
                                     std::string& failure) -> bool
    {
        out = {};
        if (!true_flight_prepare_reflection(state, failure))
        {
            return false;
        }
        const auto viewport = safe_read<std::uintptr_t>(state.engine + state.game_viewport_offset);
        out.world = safe_read<std::uintptr_t>(viewport + state.viewport_world_offset);
        const auto game_instance = safe_read<std::uintptr_t>(out.world + state.world_game_instance_offset);
        TrueFlightArrayHeader players{};
        if (!safe_copy(&players,
                       reinterpret_cast<const void*>(game_instance + state.game_instance_local_players_offset),
                       sizeof(players)) ||
            players.num < 1 || players.num > 8 || players.max < players.num || players.max > 8 || !players.data)
        {
            failure = "local_player_unavailable";
            return false;
        }
        const auto local_player = safe_read<std::uintptr_t>(players.data);
        out.controller = safe_read<std::uintptr_t>(local_player + state.player_controller_offset);
        out.pawn = safe_read<std::uintptr_t>(out.controller + state.controller_pawn_offset);
        if (!live_uobject_not_destroyed(out.pawn))
        {
            out.pawn = call_no_params_return_object(state.reflection, out.controller, "GetPawn");
        }
        if (!live_uobject_not_destroyed(out.world) ||
            !live_uobject_not_destroyed(out.controller) ||
            !live_uobject_not_destroyed(out.pawn))
        {
            failure = "local_pawn_unavailable";
            return false;
        }
        const auto local_result = call_no_params_return_bool_detail(state.reflection, out.pawn, "IsLocallyControlled");
        if (!local_result.available || !local_result.process_ok || !local_result.value)
        {
            failure = local_result.available ? "local_pawn_not_locally_controlled" : "is_locally_controlled_unavailable";
            return false;
        }
        if (!true_flight_resolve_character_mover(state.reflection,
                                                 out.pawn,
                                                 out.mover,
                                                 failure))
        {
            return false;
        }
        return true;
    }

    auto true_flight_failure_is_waiting_for_pawn(const std::string& failure) -> bool
    {
        return failure == "local_player_unavailable" ||
               failure == "local_pawn_unavailable";
    }

    auto true_flight_call_name_function(TrueFlightRuntime& state,
                                        std::uintptr_t object,
                                        std::uintptr_t function,
                                        TrueFlightFName& value,
                                        std::string& failure) -> bool
    {
        if (!function)
        {
            failure = "name_function_unavailable";
            return false;
        }
        int params_size = -1;
        const auto return_property = state.reflection.find_property(function, "ReturnValue");
        const auto parameter_layout = true_flight_parameter_layout(function);
        if (!true_flight_function_parameter_header(function,
                                                   1,
                                                   TrueFlightFNameSize,
                                                   0,
                                                   params_size) ||
            !parameter_layout.valid || parameter_layout.count != 1 ||
            parameter_layout.raw_end != TrueFlightFNameSize ||
            !true_flight_property_is_return(return_property) ||
            lower_copy(true_flight_property_class_name(state.reflection, return_property)) != "nameproperty" ||
            prop_offset(return_property) != 0 ||
            !true_flight_property_fits(return_property, params_size, TrueFlightFNameSize))
        {
            failure = "name_function_schema_invalid";
            return false;
        }
        std::vector<std::uint8_t> params(static_cast<std::size_t>(params_size), 0);
        if (!process_event(object, function, params.data(), failure) ||
            !safe_copy(&value, params.data() + prop_offset(return_property), sizeof(value)) ||
            !true_flight_fname_valid(state, value))
        {
            failure = failure.empty() ? "name_function_return_invalid" : failure;
            return false;
        }
        return true;
    }

    auto true_flight_construct_flying_name(TrueFlightRuntime& state, std::string& failure) -> bool
    {
        const auto library = true_flight_find_class_default_object(state.reflection, "KismetStringLibrary");
        const auto function = library ? state.reflection.find_function(library, "Conv_StringToName") : 0;
        const auto in_string = function ? state.reflection.find_property(function, "InString") : 0;
        const auto return_property = function ? state.reflection.find_property(function, "ReturnValue") : 0;
        int params_size = -1;
        const auto parameter_layout = true_flight_parameter_layout(function);
        if (!library || !function ||
            !true_flight_function_parameter_header(function, 2, 0x18, 0x10, params_size) ||
            !parameter_layout.valid || parameter_layout.count != 2 || parameter_layout.raw_end != 0x18 ||
            !true_flight_property_is_input(in_string) ||
            !true_flight_property_is_return(return_property) ||
            lower_copy(true_flight_property_class_name(state.reflection, in_string)) != "strproperty" ||
            lower_copy(true_flight_property_class_name(state.reflection, return_property)) != "nameproperty" ||
            !true_flight_property_fits(in_string, params_size, 16) ||
            prop_offset(in_string) != 0 ||
            !true_flight_property_fits(return_property, params_size, TrueFlightFNameSize) ||
            prop_offset(return_property) != 0x10)
        {
            failure = "conv_string_to_name_schema_invalid";
            return false;
        }
        wchar_t flying_text[] = L"Flying";
        struct FStringView
        {
            wchar_t* data;
            int num;
            int max;
        } view{flying_text, 7, 7};
        static_assert(sizeof(FStringView) == 16, "FString layout changed");
        std::vector<std::uint8_t> params(static_cast<std::size_t>(params_size), 0);
        if (!safe_copy(params.data() + prop_offset(in_string), &view, sizeof(view)) ||
            !process_event(library, function, params.data(), failure) ||
            !safe_copy(&state.flying_name,
                       params.data() + prop_offset(return_property),
                       sizeof(state.flying_name)))
        {
            failure = failure.empty() ? "conv_string_to_name_call_failed" : failure;
            return false;
        }
        std::string resolved{};
        state.flying_name_valid = true_flight_fname_valid(state, state.flying_name, &resolved) && resolved == "Flying";
        state.fname_conversion_schema_valid = state.flying_name_valid;
        if (!state.flying_name_valid)
        {
            failure = "conv_string_to_name_did_not_return_flying";
            return false;
        }
        return true;
    }

    auto true_flight_validate_movement_schema(TrueFlightRuntime& state, std::string& failure) -> bool
    {
        state.movement_function = state.reflection.find_function(state.pawn, "Movement");
        if (!state.movement_function)
        {
            // Retain the cooked-artifact spelling as a compatibility fallback,
            // but subject it to the exact same ABI validation below.
            state.movement_function = state.reflection.find_function(state.pawn, "MoveMent");
        }
        state.movement_params_size = -1;
        state.movement_x_property = state.movement_function
                                        ? state.reflection.find_property(state.movement_function, "X_Value")
                                        : 0;
        state.movement_y_property = state.movement_function
                                        ? state.reflection.find_property(state.movement_function, "Y_Value")
                                        : 0;
        state.movement_z_property = state.movement_function
                                        ? state.reflection.find_property(state.movement_function, "Z_Value")
                                        : 0;
        const auto parameter_layout = true_flight_parameter_layout(state.movement_function);
        state.move_ment_schema_valid = state.movement_function &&
                                           true_flight_function_parameter_header(state.movement_function,
                                                                                 3,
                                                                                 0x10,
                                                                                 UFunctionNoReturnValueOffset,
                                                                                 state.movement_params_size) &&
                                           parameter_layout.valid && parameter_layout.count == 3 &&
                                           parameter_layout.raw_end == 16 &&
                                           true_flight_property_is_input(state.movement_x_property) &&
                                           true_flight_property_is_input(state.movement_y_property) &&
                                           true_flight_property_is_input(state.movement_z_property) &&
                                           lower_copy(true_flight_property_class_name(
                                               state.reflection,
                                               state.movement_x_property)) == "floatproperty" &&
                                           lower_copy(true_flight_property_class_name(
                                               state.reflection,
                                               state.movement_y_property)) == "floatproperty" &&
                                           lower_copy(true_flight_property_class_name(
                                               state.reflection,
                                               state.movement_z_property)) == "doubleproperty" &&
                                           true_flight_property_fits(state.movement_x_property,
                                                                     state.movement_params_size,
                                                                     4) &&
                                           prop_offset(state.movement_x_property) == 0 &&
                                           true_flight_property_fits(state.movement_y_property,
                                                                     state.movement_params_size,
                                                                     4) &&
                                           prop_offset(state.movement_y_property) == 4 &&
                                           true_flight_property_fits(state.movement_z_property,
                                                                     state.movement_params_size,
                                                                     8) &&
                                           prop_offset(state.movement_z_property) == 8;
        if (!state.move_ment_schema_valid)
        {
            failure = "movement_function_schema_invalid";
        }
        return state.move_ment_schema_valid;
    }

    auto true_flight_validate_input_schema(TrueFlightRuntime& state, std::string& failure) -> bool
    {
        state.mover_input_cmd_context_struct = 0;
        state.mover_data_collection_struct = 0;
        state.on_produce_input_function = state.reflection.find_function(state.pawn, "OnProduceInputInBlueprint");
        const auto delta_ms = state.on_produce_input_function
                                  ? state.reflection.find_property(state.on_produce_input_function, "DeltaMs")
                                  : 0;
        const auto input_cmd = state.on_produce_input_function
                                   ? state.reflection.find_property(state.on_produce_input_function, "InputCmd")
                                   : 0;
        const auto return_value = state.on_produce_input_function
                                      ? state.reflection.find_property(state.on_produce_input_function, "ReturnValue")
                                      : 0;
        state.on_produce_params_size = -1;
        const auto input_cmd_struct = input_cmd
                                          ? safe_read<std::uintptr_t>(input_cmd + OffFStructPropertyStruct)
                                          : 0;
        const auto return_cmd_struct = return_value
                                           ? safe_read<std::uintptr_t>(return_value + OffFStructPropertyStruct)
                                           : 0;
        const auto input_collection = true_flight_find_property(state.reflection,
                                                                 input_cmd_struct,
                                                                 "InputCollection");
        const auto input_collection_struct = input_collection
                                                 ? safe_read<std::uintptr_t>(input_collection +
                                                                             OffFStructPropertyStruct)
                                                 : 0;
        state.mover_input_cmd_context_struct = input_cmd_struct;
        state.mover_data_collection_struct = input_collection_struct;
        std::uintptr_t default_input_struct = 0;
        bool default_input_super_valid = false;
        state.reflection.for_each_object([&](std::uintptr_t object) {
            if (state.reflection.object_name(object) != "MyClimbingInputBatch")
            {
                return false;
            }
            const auto path = lower_copy(state.reflection.object_path(object));
            if (!contains_text(path, "/script/penguinhotel.myclimbinginputbatch"))
            {
                return false;
            }
            if (safe_read<int>(object + OffPropertiesSize, -1) != 160)
            {
                return false;
            }
            for (auto candidate = object; candidate;
                 candidate = safe_read<std::uintptr_t>(candidate + OffSuperStruct))
            {
                if (contains_text(lower_copy(state.reflection.object_name(candidate)),
                                  "characterdefaultinputs"))
                {
                    const auto super_path = lower_copy(state.reflection.object_path(candidate));
                    if (!contains_text(super_path, "/script/mover.characterdefaultinputs") ||
                        safe_read<int>(candidate + OffPropertiesSize, -1) !=
                            TrueFlightDefaultInputSize)
                    {
                        return false;
                    }
                    default_input_struct = object;
                    default_input_super_valid = true;
                    return true;
                }
            }
            return false;
        });
        const auto suggested_mode = true_flight_find_property(state.reflection,
                                                               default_input_struct,
                                                               "SuggestedMovementMode");
        const auto move_input = true_flight_find_property(state.reflection,
                                                          default_input_struct,
                                                          "MoveInput");
        const auto input_cmd_name = lower_copy(state.reflection.object_name(input_cmd_struct));
        const auto default_input_name = lower_copy(state.reflection.object_name(default_input_struct));
        const auto on_produce_path = state.reflection.object_path(state.on_produce_input_function);
        const auto on_produce_path_lower = lower_copy(on_produce_path);
        const auto on_produce_outer = state.on_produce_input_function
                                          ? safe_read<std::uintptr_t>(state.on_produce_input_function + OffOuter)
                                          : 0;
        const auto input_cmd_path = lower_copy(state.reflection.object_path(input_cmd_struct));
        const auto input_collection_path = lower_copy(state.reflection.object_path(input_collection_struct));
        state.input_cmd_offset = prop_offset(input_cmd);
        state.return_cmd_offset = prop_offset(return_value);
        state.input_collection_offset = prop_offset(input_collection);
        state.suggested_mode_offset = prop_offset(suggested_mode);
        state.move_input_offset = prop_offset(move_input);
        const auto parameter_layout = true_flight_parameter_layout(state.on_produce_input_function);
        state.input_schema_valid = state.on_produce_input_function &&
                                       true_flight_function_parameter_header(state.on_produce_input_function,
                                                                             3,
                                                                             0x28,
                                                                             0x18,
                                                                             state.on_produce_params_size) &&
                                       parameter_layout.valid && parameter_layout.count == 3 &&
                                       parameter_layout.raw_end == 0x28 &&
                                       true_flight_property_is_input(delta_ms) &&
                                       lower_copy(true_flight_property_class_name(state.reflection,
                                                                                  delta_ms)) ==
                                           "floatproperty" &&
                                       true_flight_property_fits(delta_ms, state.on_produce_params_size, 4) &&
                                       prop_offset(delta_ms) == 0x0 &&
                                       true_flight_property_is_input(input_cmd) &&
                                       lower_copy(true_flight_property_class_name(state.reflection,
                                                                                  input_cmd)) ==
                                           "structproperty" &&
                                       true_flight_property_fits(input_cmd, state.on_produce_params_size, 16) &&
                                       prop_offset(input_cmd) == 0x8 &&
                                       true_flight_property_is_return(return_value) &&
                                       lower_copy(true_flight_property_class_name(state.reflection,
                                                                                  return_value)) ==
                                           "structproperty" &&
                                       true_flight_property_fits(return_value, state.on_produce_params_size, 16) &&
                                       prop_offset(return_value) == 0x18 &&
                                       input_cmd_struct == return_cmd_struct &&
                                       contains_text(on_produce_path_lower,
                                                     "/game/firstperson/blueprints/bp_firstpersoncharacter_main") &&
                                       state.reflection.object_name(on_produce_outer) ==
                                           "BP_FirstPersonCharacter_Main_C" &&
                                       contains_text(input_cmd_path,
                                                     "/script/mover.moverinputcmdcontext") &&
                                       contains_text(input_cmd_name, "moverinputcmdcontext") &&
                                       contains_text(default_input_name, "myclimbinginputbatch") &&
                                       default_input_super_valid &&
                                       true_flight_property_fits(input_collection, 16, 16) &&
                                       prop_offset(input_collection) == 0 &&
                                       contains_text(input_collection_path,
                                                     "/script/mover.moverdatacollection") &&
                                       safe_read<int>(input_collection_struct + OffPropertiesSize, -1) == 16 &&
                                       true_flight_property_fits(suggested_mode,
                                                                 TrueFlightDefaultInputSize,
                                                                 TrueFlightFNameSize) &&
                                       prop_offset(suggested_mode) == 0x58 &&
                                       true_flight_property_fits(move_input,
                                                                 TrueFlightDefaultInputSize,
                                                                 static_cast<int>(sizeof(sdk::FVector))) &&
                                       prop_offset(move_input) == 0x10;
        if (!state.input_schema_valid)
        {
            failure = "on_produce_input_schema_invalid input_cmd=" + input_cmd_name +
                      " default_input=" + default_input_name +
                      " function_path=" + on_produce_path;
        }
        return state.input_schema_valid;
    }

    auto true_flight_publish_network_session_truth(const TrueFlightRuntime& state) noexcept -> void
    {
        g_true_flight_network_session_schema_valid.store(
            state.network_session_schema_valid,
            std::memory_order_release);
        g_true_flight_network_session_detected.store(state.network_session_detected,
                                                      std::memory_order_release);
    }

    auto true_flight_sample_network_session(TrueFlightRuntime& state) noexcept -> void
    {
        const bool previous_session_detected = state.network_session_detected;
        const auto previous_net_driver = state.net_driver;
        state.net_driver = 0;
        state.network_session_detected = false;
        const int net_driver_offset = prop_offset(state.world_net_driver_property);
        if (state.network_session_schema_valid &&
            live_uobject_not_destroyed(state.world) &&
            net_driver_offset >= 0)
        {
            state.net_driver = safe_read<std::uintptr_t>(
                state.world + static_cast<std::uintptr_t>(net_driver_offset));
            state.network_session_detected =
                live_uobject_not_destroyed(state.net_driver) &&
                state.net_driver_class &&
                true_flight_class_derives_from_class(state.reflection,
                                                     state.net_driver,
                                                     state.net_driver_class);
        }
        if ((previous_session_detected && !state.network_session_detected) ||
            (previous_net_driver && state.net_driver != previous_net_driver))
        {
            true_flight_reset_network_transport_evidence();
        }
        true_flight_publish_network_session_truth(state);
    }

    auto true_flight_validate_network_session_schema(TrueFlightRuntime& state,
                                                      std::string& failure) -> bool
    {
        state.network_session_schema_valid = false;
        state.network_session_detected = false;
        state.net_driver = 0;
        state.net_driver_class = state.reflection.find_class("NetDriver");
        const auto world_class = state.reflection.class_ptr(state.world);
        const int world_size = world_class
                                   ? safe_read<int>(world_class + OffPropertiesSize, -1)
                                   : -1;
        state.world_net_driver_property = true_flight_find_property(state.reflection,
                                                                    world_class,
                                                                    "NetDriver");
        const auto property_class_name = lower_copy(true_flight_property_class_name(
            state.reflection,
            state.world_net_driver_property));
        const auto pointed_class = state.world_net_driver_property
                                       ? safe_read<std::uintptr_t>(
                                             state.world_net_driver_property + 0x70)
                                       : 0;
        state.network_session_schema_valid = world_class &&
            state.reflection.object_name(world_class) == "World" &&
            lower_copy(state.reflection.object_path(world_class)) == "/script/engine.world" &&
            state.world_net_driver_property && world_size >= 0x40 &&
            (property_class_name == "objectproperty" ||
             property_class_name == "objectptrproperty") &&
            true_flight_property_fits(state.world_net_driver_property, world_size, 8) &&
            state.net_driver_class && pointed_class == state.net_driver_class &&
            state.reflection.object_name(state.net_driver_class) == "NetDriver" &&
            lower_copy(state.reflection.object_path(state.net_driver_class)) ==
                "/script/engine.netdriver";
        true_flight_sample_network_session(state);
        if (!state.network_session_schema_valid)
        {
            failure = "world_net_driver_schema_invalid";
        }
        return state.network_session_schema_valid;
    }

    auto true_flight_validate_network_payload_schema(TrueFlightRuntime& state,
                                                      std::string& failure) -> bool
    {
        state.network_payload_schema_valid = false;
        state.network_physics_data_struct = 0;
        state.network_physics_mover_inputs_struct = 0;
        state.network_physics_mover_state_struct = 0;
        state.mover_sync_state_struct = 0;
        state.network_data_server_frame_offset = -1;
        state.network_data_local_frame_offset = -1;
        state.network_input_context_offset = -1;
        state.network_state_sync_context_offset = -1;
        state.network_state_mode_offset = -1;
        state.network_input_entry_size = -1;
        state.network_state_entry_size = -1;

        const auto network_data = true_flight_find_script_struct(
            state.reflection,
            "NetworkPhysicsData",
            "/script/engine.networkphysicsdata");
        const auto mover_inputs = true_flight_find_script_struct(
            state.reflection,
            "NetworkPhysicsMoverInputs",
            "/script/mover.networkphysicsmoverinputs");
        const auto mover_state = true_flight_find_script_struct(
            state.reflection,
            "NetworkPhysicsMoverState",
            "/script/mover.networkphysicsmoverstate");
        const auto input_context = true_flight_find_script_struct(
            state.reflection,
            "MoverInputCmdContext",
            "/script/mover.moverinputcmdcontext");
        const auto data_collection = true_flight_find_script_struct(
            state.reflection,
            "MoverDataCollection",
            "/script/mover.moverdatacollection");
        const auto sync_state = true_flight_find_script_struct(
            state.reflection,
            "MoverSyncState",
            "/script/mover.moversyncstate");

        const auto server_frame = true_flight_find_property(state.reflection,
                                                             network_data,
                                                             "ServerFrame");
        const auto local_frame = true_flight_find_property(state.reflection,
                                                            network_data,
                                                            "LocalFrame");
        const auto input_cmd_context = true_flight_find_property(
            state.reflection,
            mover_inputs,
            "InputCmdContext");
        const auto sync_state_context = true_flight_find_property(
            state.reflection,
            mover_state,
            "SyncStateContext");
        const auto movement_mode = true_flight_find_property(state.reflection,
                                                              sync_state,
                                                              "MovementMode");
        const auto input_collection = true_flight_find_property(state.reflection,
                                                                 input_context,
                                                                 "InputCollection");

        state.network_physics_data_struct = network_data;
        state.network_physics_mover_inputs_struct = mover_inputs;
        state.network_physics_mover_state_struct = mover_state;
        state.mover_sync_state_struct = sync_state;
        state.network_data_server_frame_offset = prop_offset(server_frame);
        state.network_data_local_frame_offset = prop_offset(local_frame);
        state.network_input_context_offset = prop_offset(input_cmd_context);
        state.network_state_sync_context_offset = prop_offset(sync_state_context);
        state.network_state_mode_offset = prop_offset(movement_mode);
        state.network_input_entry_size = mover_inputs
                                             ? safe_read<int>(mover_inputs + OffPropertiesSize, -1)
                                             : -1;
        state.network_state_entry_size = mover_state
                                             ? safe_read<int>(mover_state + OffPropertiesSize, -1)
                                             : -1;

        const auto strict_property = [&](std::uintptr_t property,
                                         const char* property_class,
                                         int container_size,
                                         int element_size,
                                         int offset) {
            return property &&
                   lower_copy(true_flight_property_class_name(state.reflection,
                                                              property)) == property_class &&
                   true_flight_property_fits(property, container_size, element_size) &&
                   prop_offset(property) == offset &&
                   !true_flight_property_is_parameter(property);
        };
        const auto strict_struct_property = [&](std::uintptr_t property,
                                                int container_size,
                                                int element_size,
                                                int offset,
                                                std::uintptr_t expected_struct) {
            return strict_property(property,
                                   "structproperty",
                                   container_size,
                                   element_size,
                                   offset) &&
                   safe_read<std::uintptr_t>(property + OffFStructPropertyStruct) ==
                       expected_struct;
        };

        state.network_payload_schema_valid =
            state.input_schema_valid && network_data && mover_inputs && mover_state &&
            input_context && data_collection && sync_state &&
            safe_read<int>(network_data + OffPropertiesSize, -1) ==
                TrueFlightNetworkPhysicsDataSize &&
            state.network_input_entry_size == TrueFlightNetworkPhysicsMoverInputsSize &&
            state.network_state_entry_size == TrueFlightNetworkPhysicsMoverStateSize &&
            safe_read<int>(input_context + OffPropertiesSize, -1) == 0x10 &&
            safe_read<int>(data_collection + OffPropertiesSize, -1) == 0x10 &&
            safe_read<int>(sync_state + OffPropertiesSize, -1) == 0x78 &&
            safe_read<std::uintptr_t>(mover_inputs + OffSuperStruct) == network_data &&
            safe_read<std::uintptr_t>(mover_state + OffSuperStruct) == network_data &&
            state.mover_input_cmd_context_struct == input_context &&
            state.mover_data_collection_struct == data_collection &&
            strict_property(server_frame,
                            "intproperty",
                            TrueFlightNetworkPhysicsDataSize,
                            4,
                            0x08) &&
            strict_property(local_frame,
                            "intproperty",
                            TrueFlightNetworkPhysicsDataSize,
                            4,
                            0x0C) &&
            strict_struct_property(input_cmd_context,
                                   TrueFlightNetworkPhysicsMoverInputsSize,
                                   0x10,
                                   0x28,
                                   input_context) &&
            strict_struct_property(sync_state_context,
                                   TrueFlightNetworkPhysicsMoverStateSize,
                                   0x78,
                                   0x28,
                                   sync_state) &&
            strict_struct_property(input_collection,
                                   0x10,
                                   0x10,
                                   0,
                                   data_collection) &&
            strict_property(movement_mode,
                            "nameproperty",
                            0x78,
                            TrueFlightFNameSize,
                            0);
        if (!state.network_payload_schema_valid)
        {
            failure = "network_physics_mover_payload_schema_invalid";
        }
        return state.network_payload_schema_valid;
    }

    auto true_flight_validate_network_backend_schema(TrueFlightRuntime& state,
                                                      std::string& failure) -> bool
    {
        state.network_backend_ready = false;
        state.network_backend_schema_valid = false;
        state.network_payload_schema_valid = false;
        state.network_component_vtable_hook_installed = false;
        state.network_backend = 0;
        state.network_physics_component = 0;
        state.backend_liaison_property = 0;
        state.backend_network_component_property = 0;
        state.replicated_inputs_property = 0;
        state.replicated_remote_inputs_property = 0;
        state.replicated_states_property = 0;
        state.server_receive_input_data_function = 0;
        state.on_rep_set_replicated_inputs_function = 0;
        state.on_rep_set_replicated_states_function = 0;
        state.server_receive_input_params_size = -1;
        state.network_backend_kind.clear();
        true_flight_publish_network_backend_truth(state);

        const auto mover_class = state.reflection.class_ptr(state.mover);
        const int mover_size = mover_class
                                   ? safe_read<int>(mover_class + OffPropertiesSize, -1)
                                   : -1;
        state.backend_liaison_property = true_flight_find_property(state.reflection,
                                                                   mover_class,
                                                                   "BackendLiaisonComp");
        if (!state.backend_liaison_property || mover_size < 0x3e0 ||
            lower_copy(true_flight_property_class_name(
                state.reflection,
                state.backend_liaison_property)) != "interfaceproperty" ||
            !true_flight_property_fits(state.backend_liaison_property, mover_size, 0x10) ||
            prop_offset(state.backend_liaison_property) != 0x3d0)
        {
            failure = "network_backend_liaison_schema_invalid";
            return false;
        }

        // FScriptInterface is { UObject*, interface-vtable* }. Only the object
        // qword is a UObject and is therefore the only half this observer uses.
        state.network_backend = safe_read<std::uintptr_t>(state.mover + 0x3d0);
        if (!live_uobject_not_destroyed(state.network_backend))
        {
            failure = "network_backend_object_unavailable";
            return false;
        }

        const auto liaison_base_class = state.reflection.find_class(
            "MoverNetworkPhysicsLiaisonComponentBase");
        const auto chaos_backend_class = state.reflection.find_class(
            "ChaosMoverBackendComponent");
        const auto network_physics_class = state.reflection.find_class(
            "NetworkPhysicsComponent");
        const bool liaison_base_class_valid = liaison_base_class &&
            lower_copy(state.reflection.object_path(liaison_base_class)) ==
                "/script/mover.movernetworkphysicsliaisoncomponentbase";
        const bool chaos_backend_class_valid = chaos_backend_class &&
            lower_copy(state.reflection.object_path(chaos_backend_class)) ==
                "/script/chaosmover.chaosmoverbackendcomponent";
        const bool network_physics_class_valid = network_physics_class &&
            lower_copy(state.reflection.object_path(network_physics_class)) ==
                "/script/engine.networkphysicscomponent";
        const bool is_chaos_backend = chaos_backend_class_valid &&
            true_flight_class_derives_from_class(state.reflection,
                                                 state.network_backend,
                                                 chaos_backend_class);
        const bool is_network_liaison = liaison_base_class_valid &&
            true_flight_class_derives_from_class(state.reflection,
                                                 state.network_backend,
                                                 liaison_base_class);
        const int expected_network_component_offset = is_chaos_backend
                                                          ? 0xc0
                                                          : (is_network_liaison ? 0x148 : -1);
        if (!network_physics_class_valid || expected_network_component_offset < 0)
        {
            failure = "network_backend_class_invalid";
            return false;
        }
        state.network_backend_kind = is_chaos_backend
                                         ? "chaos_mover_backend"
                                         : "mover_network_physics_liaison";

        const auto backend_class = state.reflection.class_ptr(state.network_backend);
        const int backend_size = backend_class
                                     ? safe_read<int>(backend_class + OffPropertiesSize, -1)
                                     : -1;
        state.backend_network_component_property = true_flight_find_property(
            state.reflection,
            backend_class,
            "NetworkPhysicsComponent");
        if (!state.backend_network_component_property ||
            backend_size < expected_network_component_offset + 8 ||
            lower_copy(true_flight_property_class_name(
                state.reflection,
                state.backend_network_component_property)) != "objectproperty" ||
            !true_flight_property_fits(state.backend_network_component_property,
                                       backend_size,
                                       8) ||
            prop_offset(state.backend_network_component_property) !=
                expected_network_component_offset)
        {
            failure = "network_physics_component_property_schema_invalid";
            return false;
        }
        state.network_physics_component = safe_read<std::uintptr_t>(
            state.network_backend +
            static_cast<std::uintptr_t>(expected_network_component_offset));
        state.network_backend_ready =
            live_uobject_not_destroyed(state.network_physics_component) &&
            true_flight_class_derives_from_class(state.reflection,
                                                 state.network_physics_component,
                                                 network_physics_class);
        true_flight_publish_network_backend_truth(state);
        if (!state.network_backend_ready)
        {
            failure = "network_physics_component_unavailable";
            return false;
        }

        const auto network_component_class = state.reflection.class_ptr(
            state.network_physics_component);
        const int network_component_size = network_component_class
                                               ? safe_read<int>(network_component_class +
                                                                    OffPropertiesSize,
                                                                -1)
                                               : -1;
        state.replicated_inputs_property = true_flight_find_property(
            state.reflection,
            network_component_class,
            "ReplicatedInputs");
        state.replicated_remote_inputs_property = true_flight_find_property(
            state.reflection,
            network_component_class,
            "ReplicatedRemoteInputs");
        state.replicated_states_property = true_flight_find_property(
            state.reflection,
            network_component_class,
            "ReplicatedStates");
        const auto input_proxy_struct = state.replicated_inputs_property
                                            ? safe_read<std::uintptr_t>(
                                                  state.replicated_inputs_property +
                                                  OffFStructPropertyStruct)
                                            : 0;
        const auto remote_input_proxy_struct = state.replicated_remote_inputs_property
                                                   ? safe_read<std::uintptr_t>(
                                                         state.replicated_remote_inputs_property +
                                                         OffFStructPropertyStruct)
                                                   : 0;
        const auto state_proxy_struct = state.replicated_states_property
                                            ? safe_read<std::uintptr_t>(
                                                  state.replicated_states_property +
                                                  OffFStructPropertyStruct)
                                            : 0;
        const auto base_proxy_struct = true_flight_find_script_struct(
            state.reflection,
            "NetworkPhysicsRewindDataProxy",
            "/script/engine.networkphysicsrewinddataproxy");
        const auto proxy_owner_property = true_flight_find_property(
            state.reflection,
            base_proxy_struct,
            "Owner");
        const auto proxy_owner_property_class = lower_copy(
            true_flight_property_class_name(state.reflection,
                                            proxy_owner_property));
        const auto proxy_owner_pointed_class = proxy_owner_property
                                                   ? safe_read<std::uintptr_t>(
                                                         proxy_owner_property + 0x70)
                                                   : 0;
        const auto strict_struct_property = [&](std::uintptr_t property,
                                                 int expected_offset) {
            constexpr std::uint64_t CpfNet = 0x20ULL;
            constexpr std::uint64_t CpfRepNotify = 0x100000000ULL;
            const auto flags = property
                                   ? safe_read<std::uint64_t>(property + 0x38, 0)
                                   : 0;
            return property && network_component_size >= expected_offset + 0x18 &&
                   lower_copy(true_flight_property_class_name(state.reflection,
                                                              property)) == "structproperty" &&
                   true_flight_property_fits(property,
                                              network_component_size,
                                              0x18) &&
                   prop_offset(property) == expected_offset &&
                   (flags & (CpfNet | CpfRepNotify)) ==
                       (CpfNet | CpfRepNotify);
        };
        if (!strict_struct_property(state.replicated_inputs_property, 0x118) ||
            !strict_struct_property(state.replicated_remote_inputs_property, 0x130) ||
            !strict_struct_property(state.replicated_states_property, 0x148) ||
            !base_proxy_struct ||
            safe_read<int>(base_proxy_struct + OffPropertiesSize, -1) != 0x18 ||
            !proxy_owner_property ||
            (proxy_owner_property_class != "objectproperty" &&
             proxy_owner_property_class != "objectptrproperty") ||
            !true_flight_property_fits(proxy_owner_property, 0x18, 8) ||
            prop_offset(proxy_owner_property) != 0x08 ||
            proxy_owner_pointed_class != network_physics_class ||
            !input_proxy_struct ||
            state.reflection.object_name(input_proxy_struct) !=
                "NetworkPhysicsRewindDataInputProxy" ||
            lower_copy(state.reflection.object_path(input_proxy_struct)) !=
                "/script/engine.networkphysicsrewinddatainputproxy" ||
            safe_read<int>(input_proxy_struct + OffPropertiesSize, -1) != 0x18 ||
            safe_read<std::uintptr_t>(input_proxy_struct + OffSuperStruct) !=
                base_proxy_struct ||
            !remote_input_proxy_struct ||
            state.reflection.object_name(remote_input_proxy_struct) !=
                "NetworkPhysicsRewindDataRemoteInputProxy" ||
            lower_copy(state.reflection.object_path(remote_input_proxy_struct)) !=
                "/script/engine.networkphysicsrewinddataremoteinputproxy" ||
            safe_read<int>(remote_input_proxy_struct + OffPropertiesSize, -1) != 0x18 ||
            safe_read<std::uintptr_t>(remote_input_proxy_struct + OffSuperStruct) !=
                base_proxy_struct ||
            !state_proxy_struct ||
            state.reflection.object_name(state_proxy_struct) !=
                "NetworkPhysicsRewindDataStateProxy" ||
            lower_copy(state.reflection.object_path(state_proxy_struct)) !=
                "/script/engine.networkphysicsrewinddatastateproxy" ||
            safe_read<int>(state_proxy_struct + OffPropertiesSize, -1) != 0x18 ||
            safe_read<std::uintptr_t>(state_proxy_struct + OffSuperStruct) !=
                base_proxy_struct)
        {
            failure = "network_physics_replicated_property_schema_invalid";
            return false;
        }

        if (!true_flight_validate_network_payload_schema(state, failure))
        {
            return false;
        }

        state.server_receive_input_data_function = state.reflection.find_function(
            state.network_physics_component,
            "ServerReceiveInputData");
        state.on_rep_set_replicated_inputs_function = state.reflection.find_function(
            state.network_physics_component,
            "OnRep_SetReplicatedInputs");
        state.on_rep_set_replicated_states_function = state.reflection.find_function(
            state.network_physics_component,
            "OnRep_SetReplicatedStates");
        const auto client_inputs = state.server_receive_input_data_function
                                       ? state.reflection.find_property(
                                             state.server_receive_input_data_function,
                                             "ClientInputs")
                                       : 0;
        const auto client_inputs_struct = client_inputs
                                              ? safe_read<std::uintptr_t>(
                                                    client_inputs + OffFStructPropertyStruct)
                                              : 0;
        const auto server_parameter_layout = true_flight_parameter_layout(
            state.server_receive_input_data_function);
        int on_rep_inputs_params_size = -1;
        int on_rep_states_params_size = -1;
        const auto on_rep_inputs_layout = true_flight_parameter_layout(
            state.on_rep_set_replicated_inputs_function);
        const auto on_rep_states_layout = true_flight_parameter_layout(
            state.on_rep_set_replicated_states_function);
        constexpr std::uint32_t FuncNet = 0x00000040U;
        constexpr std::uint32_t FuncNative = 0x00000400U;
        constexpr std::uint32_t FuncNetMulticast = 0x00004000U;
        constexpr std::uint32_t FuncNetServer = 0x00200000U;
        constexpr std::uint32_t FuncNetClient = 0x01000000U;
        const auto server_function_flags = state.server_receive_input_data_function
                                               ? safe_read<std::uint32_t>(
                                                     state.server_receive_input_data_function +
                                                     OffUFunctionFunctionFlags,
                                                     0)
                                               : 0;
        const auto on_rep_inputs_function_flags =
            state.on_rep_set_replicated_inputs_function
                ? safe_read<std::uint32_t>(
                      state.on_rep_set_replicated_inputs_function +
                          OffUFunctionFunctionFlags,
                      0)
                : 0;
        const auto on_rep_states_function_flags =
            state.on_rep_set_replicated_states_function
                ? safe_read<std::uint32_t>(
                      state.on_rep_set_replicated_states_function +
                          OffUFunctionFunctionFlags,
                      0)
                : 0;
        const auto exact_server_rpc_flags =
            (server_function_flags & (FuncNet | FuncNative | FuncNetServer)) ==
                (FuncNet | FuncNative | FuncNetServer) &&
            (server_function_flags & (FuncNetClient | FuncNetMulticast)) == 0;
        const auto exact_local_notify_flags = [&](std::uint32_t flags) {
            return (flags & FuncNative) != 0 &&
                   (flags & (FuncNet | FuncNetServer | FuncNetClient |
                             FuncNetMulticast)) == 0;
        };
        const auto function_has_network_outer = [&](std::uintptr_t function) {
            return function && safe_read<std::uintptr_t>(function + OffOuter) ==
                                   network_physics_class;
        };
        state.network_backend_schema_valid =
            state.network_payload_schema_valid &&
            exact_server_rpc_flags &&
            function_has_network_outer(state.server_receive_input_data_function) &&
            state.reflection.object_name(state.server_receive_input_data_function) ==
                "ServerReceiveInputData" &&
            true_flight_function_parameter_header(
                state.server_receive_input_data_function,
                1,
                0x18,
                UFunctionNoReturnValueOffset,
                state.server_receive_input_params_size) &&
            server_parameter_layout.valid && server_parameter_layout.count == 1 &&
            server_parameter_layout.raw_end == 0x18 &&
            true_flight_property_is_input(client_inputs) &&
            lower_copy(true_flight_property_class_name(state.reflection,
                                                       client_inputs)) == "structproperty" &&
            true_flight_property_fits(client_inputs,
                                      state.server_receive_input_params_size,
                                      0x18) &&
            prop_offset(client_inputs) == 0 && client_inputs_struct == input_proxy_struct &&
            exact_local_notify_flags(on_rep_inputs_function_flags) &&
            function_has_network_outer(state.on_rep_set_replicated_inputs_function) &&
            state.reflection.object_name(state.on_rep_set_replicated_inputs_function) ==
                "OnRep_SetReplicatedInputs" &&
            true_flight_function_parameter_header(
                state.on_rep_set_replicated_inputs_function,
                0,
                0,
                UFunctionNoReturnValueOffset,
                on_rep_inputs_params_size) &&
            on_rep_inputs_layout.valid && on_rep_inputs_layout.count == 0 &&
            on_rep_inputs_layout.raw_end == 0 &&
            exact_local_notify_flags(on_rep_states_function_flags) &&
            function_has_network_outer(state.on_rep_set_replicated_states_function) &&
            state.reflection.object_name(state.on_rep_set_replicated_states_function) ==
                "OnRep_SetReplicatedStates" &&
            true_flight_function_parameter_header(
                state.on_rep_set_replicated_states_function,
                0,
                0,
                UFunctionNoReturnValueOffset,
                on_rep_states_params_size) &&
            on_rep_states_layout.valid && on_rep_states_layout.count == 0 &&
            on_rep_states_layout.raw_end == 0;
        true_flight_publish_network_backend_truth(state);
        if (!state.network_backend_schema_valid)
        {
            failure = "network_physics_function_schema_invalid";
        }
        return state.network_backend_schema_valid;
    }

    auto true_flight_network_backend_still_current(const TrueFlightRuntime& state) noexcept -> bool
    {
        if (!state.network_backend_schema_valid ||
            !live_uobject_not_destroyed(state.mover) ||
            !live_uobject_not_destroyed(state.network_backend) ||
            !live_uobject_not_destroyed(state.network_physics_component) ||
            prop_offset(state.backend_liaison_property) != 0x3d0)
        {
            return false;
        }
        const int network_component_offset = prop_offset(
            state.backend_network_component_property);
        return (network_component_offset == 0xc0 || network_component_offset == 0x148) &&
               safe_read<std::uintptr_t>(state.mover + 0x3d0) == state.network_backend &&
               safe_read<std::uintptr_t>(
                   state.network_backend +
                   static_cast<std::uintptr_t>(network_component_offset)) ==
                   state.network_physics_component;
    }

    auto true_flight_call_movement(TrueFlightRuntime& state,
                                   double x,
                                   double y,
                                   double z,
                                   std::string& failure) -> bool
    {
        if (!runtime_contract::true_flight_axis_input_valid(x, y, z))
        {
            failure = "movement_axis_out_of_range";
            return false;
        }
        if (!state.move_ment_schema_valid || !live_uobject_not_destroyed(state.pawn))
        {
            failure = "movement_function_unavailable";
            return false;
        }
        // The validated MoveMent ABI is exactly float,float,double (0x10).
        // Keep this produced-input hot path allocation-free.
        std::array<std::uint8_t, 0x10> params{};
        const float x_value = static_cast<float>(x);
        const float y_value = static_cast<float>(y);
        std::memcpy(params.data(), &x_value, sizeof(x_value));
        std::memcpy(params.data() + 0x4, &y_value, sizeof(y_value));
        std::memcpy(params.data() + 0x8, &z, sizeof(z));
        if (!process_event(state.pawn, state.movement_function, params.data(), failure))
        {
            failure = failure.empty() ? "movement_call_failed" : failure;
            return false;
        }
        ++state.movement_calls;
        if (x == 0.0 && y == 0.0 && z == 0.0)
        {
            ++state.zero_movement_calls;
        }
        return true;
    }

    auto true_flight_sample_mode(TrueFlightRuntime& state) -> void
    {
        if (!live_uobject_not_destroyed(state.mover) || !state.get_mode_name_function)
        {
            state.observed_name_valid = false;
            return;
        }
        std::string failure{};
        TrueFlightFName observed{};
        state.observed_name_valid = true_flight_call_name_function(state,
                                                                    state.mover,
                                                                    state.get_mode_name_function,
                                                                    observed,
                                                                    failure);
        if (state.observed_name_valid)
        {
            state.observed_name = observed;
        }
        else if (!failure.empty())
        {
            state.last_error = failure;
        }
    }

    auto true_flight_call_vector_return(TrueFlightRuntime& state,
                                        std::uintptr_t object,
                                        std::uintptr_t function,
                                        sdk::FVector& value) -> bool
    {
        if (!live_uobject_not_destroyed(object) || !function)
        {
            return false;
        }
        int params_size = -1;
        const auto return_property = state.reflection.find_property(function, "ReturnValue");
        const auto parameter_layout = true_flight_parameter_layout(function);
        if (!true_flight_function_parameter_header(function,
                                                   1,
                                                   static_cast<int>(sizeof(value)),
                                                   0,
                                                   params_size) ||
            !parameter_layout.valid || parameter_layout.count != 1 ||
            parameter_layout.raw_end != static_cast<int>(sizeof(value)) ||
            !true_flight_property_is_return(return_property) ||
            lower_copy(true_flight_property_class_name(state.reflection, return_property)) != "structproperty" ||
            prop_offset(return_property) != 0 ||
            !true_flight_property_fits(return_property, params_size, static_cast<int>(sizeof(value))))
        {
            return false;
        }
        std::vector<std::uint8_t> params(static_cast<std::size_t>(params_size), 0);
        std::string failure{};
        return process_event(object, function, params.data(), failure) &&
               safe_copy(&value, params.data() + prop_offset(return_property), sizeof(value)) &&
               runtime_contract::true_flight_world_vector_valid(value.X, value.Y, value.Z);
    }

    auto true_flight_read_fstring_property(TrueFlightRuntime& state,
                                           std::uintptr_t object,
                                           const char* property_name,
                                           std::string& value) -> bool
    {
        value.clear();
        const auto property = live_uobject_not_destroyed(object)
                                  ? find_object_property(state.reflection, object, property_name)
                                  : 0;
        if (!property || prop_element_size(property) != 16 || prop_offset(property) < 0)
        {
            return false;
        }
        TrueFlightArrayHeader string_header{};
        if (!safe_copy(&string_header,
                       reinterpret_cast<const void*>(object + prop_offset(property)),
                       sizeof(string_header)) ||
            !string_header.data || string_header.num < 1 || string_header.num > 128 ||
            string_header.max < string_header.num || string_header.max > 256)
        {
            return false;
        }
        std::wstring wide(static_cast<std::size_t>(string_header.num - 1), L'\0');
        if (!wide.empty() &&
            !safe_copy(wide.data(),
                       reinterpret_cast<const void*>(string_header.data),
                       wide.size() * sizeof(wchar_t)))
        {
            return false;
        }
        const int utf8_length = WideCharToMultiByte(CP_UTF8,
                                                     WC_ERR_INVALID_CHARS,
                                                     wide.data(),
                                                     static_cast<int>(wide.size()),
                                                     nullptr,
                                                     0,
                                                     nullptr,
                                                     nullptr);
        if ((!wide.empty() && utf8_length <= 0) || utf8_length > 512)
        {
            return false;
        }
        value.resize(static_cast<std::size_t>(utf8_length));
        if (utf8_length > 0 &&
            WideCharToMultiByte(CP_UTF8,
                                WC_ERR_INVALID_CHARS,
                                wide.data(),
                                static_cast<int>(wide.size()),
                                value.data(),
                                utf8_length,
                                nullptr,
                                nullptr) != utf8_length)
        {
            value.clear();
            return false;
        }
        return true;
    }

    auto true_flight_sample_player_identity(TrueFlightRuntime& state,
                                            std::uintptr_t pawn,
                                            std::uintptr_t& player_state,
                                            bool& player_id_available,
                                            int& player_id,
                                            std::string& player_name,
                                            bool& local_role_available,
                                            std::uint8_t& local_role,
                                            bool& remote_role_available,
                                            std::uint8_t& remote_role) -> void
    {
        player_state = read_object_property_by_names(state.reflection, pawn, {"PlayerState"});
        player_id_available = false;
        player_id = -1;
        player_name.clear();
        if (live_uobject_not_destroyed(player_state))
        {
            const auto player_id_property = find_object_property(state.reflection, player_state, "PlayerId");
            if (player_id_property && prop_element_size(player_id_property) == 4 &&
                prop_offset(player_id_property) >= 0)
            {
                player_id = safe_read<int>(player_state + prop_offset(player_id_property), -1);
                player_id_available = player_id >= 0;
            }
            (void)true_flight_read_fstring_property(state,
                                                    player_state,
                                                    "PlayerNamePrivate",
                                                    player_name);
        }
        auto read_role = [&](const char* primary,
                             const char* fallback,
                             bool& available,
                             std::uint8_t& role) {
            auto property = find_object_property(state.reflection, pawn, primary);
            if (!property && fallback)
            {
                property = find_object_property(state.reflection, pawn, fallback);
            }
            available = property && prop_element_size(property) == 1 && prop_offset(property) >= 0;
            role = available ? safe_read<std::uint8_t>(pawn + prop_offset(property), 0) : 0;
        };
        read_role("LocalRole", "Role", local_role_available, local_role);
        read_role("RemoteRole", nullptr, remote_role_available, remote_role);
    }

    auto true_flight_correlation_id(bool player_id_available,
                                    int player_id,
                                    const std::string& player_name) -> std::string
    {
        if (!player_id_available && player_name.empty())
        {
            return {};
        }
        return std::string(player_id_available ? "player_id:" + std::to_string(player_id) : "player_id:unknown") +
               "|name:" + player_name;
    }

    auto true_flight_reset_observer_truth(TrueFlightRuntime& state,
                                          bool reset_scan) -> void
    {
        state.observed_pawns_json = "[]";
        state.observed_pawns_count = 0;
        state.observed_pawns_schema_valid = false;
        state.observed_player_array_schema_valid = false;
        state.observed_player_array_count = 0;
        if (!reset_scan)
        {
            return;
        }
        state.observed_pawns_sample_tick_ms = 0;
        state.observed_scan_complete = false;
        state.observed_scan_cursor = 0;
        state.observed_scan_total = 0;
        state.observed_scan_level = 0;
        state.observed_scan_completed_tick_ms = 0;
        state.observed_pawn_candidates.clear();
        state.observed_pawn_class_cache.clear();
    }

    auto true_flight_sample_observed_pawns(
        TrueFlightRuntime& state,
        const std::atomic<bool>* cancelled = nullptr) -> void
    {
        const auto is_cancelled = [&]() {
            return cancelled && cancelled->load(std::memory_order_acquire);
        };
        const auto expected_thread = g_game_thread_id.load(std::memory_order_acquire);
        if (is_cancelled() || !expected_thread || GetCurrentThreadId() != expected_thread)
        {
            return;
        }
        const auto now = GetTickCount64();
        if (state.observed_pawns_sample_tick_ms &&
            now - state.observed_pawns_sample_tick_ms < 300)
        {
            return;
        }
        state.observed_pawns_sample_tick_ms = now;
        // Every attempted sample starts with empty, invalid truth.  In
        // particular, never carry a formerly valid GameState.PlayerArray
        // schema/count through an early return after travel or pawn teardown.
        true_flight_reset_observer_truth(state, false);
        if (!state.reflection_ready || !live_uobject_not_destroyed(state.pawn))
        {
            return;
        }
        const auto local_level = read_object_property_by_names(state.reflection,
                                                                state.pawn,
                                                                {"Level", "LevelPrivate"});
        const int object_count = state.reflection.object_count();
        if (!state.player_pawn_base_class || !live_uobject(local_level) || object_count <= 0)
        {
            return;
        }
        state.observed_pawns_schema_valid = true;
        // The supported sessions are far below this bound; keep substantial
        // headroom so telemetry never silently assumes a 16-player limit.
        constexpr int MaximumObservedPawns = 128;
        const bool reset_scan = state.observed_scan_level != local_level ||
                                state.observed_pawn_candidates.empty() ||
                                state.observed_pawn_candidates.front() != state.pawn;
        if (reset_scan)
        {
            state.observed_scan_level = local_level;
            state.observed_scan_total = object_count;
            state.observed_scan_cursor = 0;
            state.observed_scan_complete = false;
            state.observed_scan_completed_tick_ms = 0;
            state.observed_pawn_candidates.clear();
            state.observed_pawn_candidates.reserve(MaximumObservedPawns);
            state.observed_pawn_candidates.push_back(state.pawn);
            state.observed_pawn_class_cache.clear();
        }
        else
        {
            state.observed_pawn_candidates.erase(
                std::remove_if(state.observed_pawn_candidates.begin() + 1,
                               state.observed_pawn_candidates.end(),
                               [&](std::uintptr_t candidate) {
                                   return !live_uobject_not_destroyed(candidate) ||
                                          !true_flight_class_derives_from_class(
                                              state.reflection,
                                              candidate,
                                              state.player_pawn_base_class) ||
                                          read_object_property_by_names(
                                              state.reflection,
                                              candidate,
                                              {"Level", "LevelPrivate"}) != local_level;
                               }),
                state.observed_pawn_candidates.end());
            if (object_count != state.observed_scan_total)
            {
                state.observed_scan_total = object_count;
                state.observed_scan_cursor = std::min(state.observed_scan_cursor, object_count);
                state.observed_scan_complete = state.observed_scan_cursor >= object_count;
            }
            if (state.observed_scan_complete && state.observed_scan_completed_tick_ms &&
                now - state.observed_scan_completed_tick_ms >= 1000)
            {
                // Revisit reused GUObject slots even when NumElements is stable.
                state.observed_scan_cursor = 0;
                state.observed_scan_total = object_count;
                state.observed_scan_complete = false;
                state.observed_scan_completed_tick_ms = 0;
            }
        }

        const auto consider_candidate = [&](std::uintptr_t candidate, bool require_same_level) {
            if (!candidate || candidate == state.pawn || !live_uobject_not_destroyed(candidate))
            {
                return;
            }
            const auto candidate_class = state.reflection.class_ptr(candidate);
            auto cached_class = state.observed_pawn_class_cache.find(candidate_class);
            if (cached_class == state.observed_pawn_class_cache.end())
            {
                const bool derives = true_flight_class_derives_from_class(state.reflection,
                                                                           candidate,
                                                                           state.player_pawn_base_class);
                cached_class = state.observed_pawn_class_cache.emplace(candidate_class, derives).first;
            }
            if (!cached_class->second ||
                (require_same_level &&
                 read_object_property_by_names(state.reflection,
                                               candidate,
                                               {"Level", "LevelPrivate"}) != local_level))
            {
                return;
            }
            if (state.observed_pawn_candidates.size() <
                    static_cast<std::size_t>(MaximumObservedPawns) &&
                std::find(state.observed_pawn_candidates.begin(),
                          state.observed_pawn_candidates.end(),
                          candidate) == state.observed_pawn_candidates.end())
            {
                state.observed_pawn_candidates.push_back(candidate);
            }
        };

        // GameState.PlayerArray is the replicated, client-visible roster. Use
        // it as the authoritative bounded source and retain the incremental
        // GUObject walk only when this reflected schema is unavailable.
        const auto game_state_property = find_object_property(state.reflection,
                                                               state.world,
                                                               "GameState");
        const auto game_state_property_class = lower_copy(
            true_flight_property_class_name(state.reflection, game_state_property));
        const bool game_state_schema_valid = game_state_property &&
                                             (game_state_property_class == "objectproperty" ||
                                              game_state_property_class == "objectptrproperty") &&
                                             true_flight_property_fits(
                                                 game_state_property,
                                                 safe_read<int>(state.reflection.class_ptr(state.world) +
                                                                    OffPropertiesSize,
                                                                -1),
                                                 static_cast<int>(sizeof(std::uintptr_t)));
        const auto game_state = game_state_schema_valid
                                    ? safe_read<std::uintptr_t>(state.world +
                                                                prop_offset(game_state_property))
                                    : 0;
        const auto player_array_property = live_uobject_not_destroyed(game_state)
                                               ? find_object_property(state.reflection,
                                                                      game_state,
                                                                      "PlayerArray")
                                               : 0;
        const auto player_array_inner = player_array_property
                                            ? safe_read<std::uintptr_t>(player_array_property + 0x70)
                                            : 0;
        const auto player_array_class = lower_copy(
            true_flight_property_class_name(state.reflection, player_array_property));
        const auto player_array_inner_class = lower_copy(
            true_flight_property_class_name(state.reflection, player_array_inner));
        TrueFlightArrayHeader player_array{};
        state.observed_player_array_schema_valid =
            player_array_property && player_array_inner && player_array_class == "arrayproperty" &&
            (player_array_inner_class == "objectproperty" ||
             player_array_inner_class == "objectptrproperty") &&
            true_flight_property_fits(
                player_array_property,
                safe_read<int>(state.reflection.class_ptr(game_state) + OffPropertiesSize, -1),
                16) &&
            safe_read<int>(player_array_inner + 0x30, 0) == 1 &&
            prop_element_size(player_array_inner) == static_cast<int>(sizeof(std::uintptr_t)) &&
            safe_copy(&player_array,
                      reinterpret_cast<const void*>(game_state + prop_offset(player_array_property)),
                      sizeof(player_array)) &&
            player_array.num >= 0 && player_array.num <= MaximumObservedPawns &&
            player_array.max >= player_array.num && player_array.max <= 512 &&
            (player_array.num == 0 || player_array.data != 0);
        const auto local_player_state_property = find_object_property(state.reflection,
                                                                       state.pawn,
                                                                       "PlayerState");
        const auto local_player_state_property_class = lower_copy(
            true_flight_property_class_name(state.reflection, local_player_state_property));
        const bool local_player_state_schema_valid = local_player_state_property &&
                                                     (local_player_state_property_class == "objectproperty" ||
                                                      local_player_state_property_class == "objectptrproperty") &&
                                                     true_flight_property_fits(
                                                         local_player_state_property,
                                                         safe_read<int>(state.reflection.class_ptr(state.pawn) +
                                                                            OffPropertiesSize,
                                                                        -1),
                                                         static_cast<int>(sizeof(std::uintptr_t)));
        const auto local_player_state = local_player_state_schema_valid
                                            ? safe_read<std::uintptr_t>(
                                                  state.pawn + prop_offset(local_player_state_property))
                                            : 0;
        const auto pawn_private_property = live_uobject_not_destroyed(local_player_state)
                                               ? find_object_property(state.reflection,
                                                                      local_player_state,
                                                                      "PawnPrivate")
                                               : 0;
        const auto pawn_private_property_class = lower_copy(
            true_flight_property_class_name(state.reflection, pawn_private_property));
        const bool pawn_private_schema_valid = pawn_private_property &&
                                               (pawn_private_property_class == "objectproperty" ||
                                                pawn_private_property_class == "objectptrproperty") &&
                                               true_flight_property_fits(
                                                   pawn_private_property,
                                                   safe_read<int>(state.reflection.class_ptr(local_player_state) +
                                                                      OffPropertiesSize,
                                                                  -1),
                                                   static_cast<int>(sizeof(std::uintptr_t))) &&
                                               safe_read<std::uintptr_t>(
                                                   local_player_state + prop_offset(pawn_private_property)) ==
                                                   state.pawn;
        state.observed_player_array_schema_valid = state.observed_player_array_schema_valid &&
                                                   local_player_state_schema_valid &&
                                                   pawn_private_schema_valid;
        state.observed_player_array_count = state.observed_player_array_schema_valid
                                                ? player_array.num
                                                : 0;
        if (state.observed_player_array_schema_valid)
        {
            state.observed_pawn_candidates.clear();
            state.observed_pawn_candidates.reserve(MaximumObservedPawns);
            state.observed_pawn_candidates.push_back(state.pawn);
            for (int index = 0; index < player_array.num && !is_cancelled(); ++index)
            {
                const auto player_state = safe_read<std::uintptr_t>(
                    player_array.data + static_cast<std::uintptr_t>(index) * sizeof(std::uintptr_t));
                const auto candidate = live_uobject_not_destroyed(player_state)
                                           ? safe_read<std::uintptr_t>(
                                                 player_state + prop_offset(pawn_private_property))
                                           : 0;
                consider_candidate(candidate, false);
            }
        }

        constexpr int MaximumSlotsPerSlice = 65536;
        int scanned = 0;
        const auto guobject_deadline = std::chrono::steady_clock::now() +
                                       std::chrono::milliseconds(20);
        while (!state.observed_player_array_schema_valid && !state.observed_scan_complete &&
               state.observed_scan_cursor < state.observed_scan_total &&
               state.observed_pawn_candidates.size() < static_cast<std::size_t>(MaximumObservedPawns) &&
               scanned < MaximumSlotsPerSlice && !is_cancelled() &&
               std::chrono::steady_clock::now() < guobject_deadline)
        {
            const auto candidate = state.reflection.object_at_validated(state.observed_scan_cursor++,
                                                                         state.observed_scan_total);
            ++scanned;
            consider_candidate(candidate, true);
        }
        state.observed_scan_complete = state.observed_scan_cursor >= state.observed_scan_total ||
                                       state.observed_pawn_candidates.size() >=
                                           static_cast<std::size_t>(MaximumObservedPawns);
        if (state.observed_scan_complete && !state.observed_scan_completed_tick_ms)
        {
            state.observed_scan_completed_tick_ms = now;
        }
        if (is_cancelled())
        {
            return;
        }

        std::string observed_json{"["};
        int observed_count = 0;
        const auto sample_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(30);
        for (const auto candidate : state.observed_pawn_candidates)
        {
            if (is_cancelled() || std::chrono::steady_clock::now() >= sample_deadline)
            {
                break;
            }
            if (!live_uobject_not_destroyed(candidate))
            {
                continue;
            }
            sdk::FVector location{};
            const auto location_function = state.reflection.find_function(candidate, "K2_GetActorLocation");
            const bool location_valid = true_flight_call_vector_return(state,
                                                                        candidate,
                                                                        location_function,
                                                                        location);
            TrueFlightFName mode{};
            std::string failure{};
            std::uintptr_t candidate_mover = 0;
            const bool mover_valid = !is_cancelled() &&
                                     true_flight_resolve_character_mover(state.reflection,
                                                                         candidate,
                                                                         candidate_mover,
                                                                         failure);
            const auto mode_function = mover_valid
                                           ? state.reflection.find_function(candidate_mover,
                                                                            "GetMovementModeName")
                                           : 0;
            const bool mode_valid = mover_valid && !is_cancelled() &&
                                    true_flight_call_name_function(state,
                                                                   candidate_mover,
                                                                   mode_function,
                                                                   mode,
                                                                   failure);
            if (!location_valid || !mode_valid || is_cancelled())
            {
                continue;
            }
            const auto local = call_no_params_return_bool_detail(state.reflection,
                                                                  candidate,
                                                                  "IsLocallyControlled");
            const auto authority = call_no_params_return_bool_detail(state.reflection,
                                                                      candidate,
                                                                      "HasAuthority");
            std::uintptr_t player_state = 0;
            bool player_id_available = false;
            int player_id = -1;
            std::string player_name{};
            bool local_role_available = false;
            std::uint8_t local_role = 0;
            bool remote_role_available = false;
            std::uint8_t remote_role = 0;
            true_flight_sample_player_identity(state,
                                               candidate,
                                               player_state,
                                               player_id_available,
                                               player_id,
                                               player_name,
                                               local_role_available,
                                               local_role,
                                               remote_role_available,
                                               remote_role);
            const bool authority_available = (authority.available && authority.process_ok) ||
                                             local_role_available;
            const bool authority_value = authority.available && authority.process_ok
                                             ? authority.value
                                             : (local_role_available && local_role == 3);
            const char* authority_source = authority.available && authority.process_ok
                                               ? "function"
                                               : (local_role_available ? "local_role" : "unavailable");
            if (observed_count > 0)
            {
                observed_json += ",";
            }
            observed_json += "{\"correlation_id\":\"" +
                             json_escape(true_flight_correlation_id(player_id_available,
                                                                    player_id,
                                                                    player_name)) +
                             "\"";
            observed_json += ",\"player_id_available\":" +
                             std::string(json_bool(player_id_available));
            observed_json += ",\"player_id\":" + std::to_string(player_id);
            observed_json += ",\"player_name\":\"" + json_escape(player_name) + "\"";
            observed_json += ",\"pawn\":\"" + hex_address(candidate) + "\"";
            observed_json += ",\"is_local_pawn\":" + std::string(json_bool(candidate == state.pawn));
            observed_json += ",\"is_locally_controlled_available\":" +
                             std::string(json_bool(local.available && local.process_ok));
            observed_json += ",\"is_locally_controlled\":" +
                             std::string(json_bool(local.available && local.process_ok && local.value));
            observed_json += ",\"has_authority_available\":" +
                             std::string(json_bool(authority_available));
            observed_json += ",\"has_authority\":" +
                             std::string(json_bool(authority_available && authority_value));
            observed_json += ",\"has_authority_source\":\"" + std::string(authority_source) + "\"";
            observed_json += ",\"local_role_available\":" +
                             std::string(json_bool(local_role_available));
            observed_json += ",\"local_role\":" +
                             std::to_string(static_cast<unsigned>(local_role));
            observed_json += ",\"remote_role_available\":" +
                             std::string(json_bool(remote_role_available));
            observed_json += ",\"remote_role\":" +
                             std::to_string(static_cast<unsigned>(remote_role));
            observed_json += ",\"mode\":\"" + json_escape(true_flight_fname_text(state, mode)) + "\"";
            observed_json += ",\"location_x\":" + std::to_string(location.X);
            observed_json += ",\"location_y\":" + std::to_string(location.Y);
            observed_json += ",\"location_z\":" + std::to_string(location.Z) + "}";
            ++observed_count;
        }
        observed_json += "]";
        if (!is_cancelled())
        {
            state.observed_pawns_json = std::move(observed_json);
            state.observed_pawns_count = observed_count;
        }
    }

    auto true_flight_sample_telemetry(TrueFlightRuntime& state) -> void
    {
        true_flight_sample_network_session(state);
        if (!live_uobject_not_destroyed(state.pawn))
        {
            state.location_valid = false;
            state.velocity_valid = false;
            return;
        }
        true_flight_sample_mode(state);
        state.location_valid = true_flight_call_vector_return(state,
                                                               state.pawn,
                                                               state.get_location_function,
                                                               state.location);
        state.velocity_valid = true_flight_call_vector_return(state,
                                                               state.mover,
                                                               state.get_velocity_function,
                                                               state.velocity);
        const auto authority = call_no_params_return_bool_detail(state.reflection, state.pawn, "HasAuthority");
        state.has_authority_available = authority.available && authority.process_ok;
        state.has_authority = state.has_authority_available && authority.value;
        const auto local = call_no_params_return_bool_detail(state.reflection, state.pawn, "IsLocallyControlled");
        state.locally_controlled_available = local.available && local.process_ok;
        state.locally_controlled = state.locally_controlled_available && local.value;
        true_flight_sample_player_identity(state,
                                           state.pawn,
                                           state.player_state,
                                           state.player_id_available,
                                           state.player_id,
                                           state.player_name,
                                           state.local_role_available,
                                           state.local_role,
                                           state.remote_role_available,
                                           state.remote_role);
        if (state.has_authority_available)
        {
            state.has_authority_source = "function";
        }
        else if (state.local_role_available)
        {
            state.has_authority_available = true;
            state.has_authority = state.local_role == 3;
            state.has_authority_source = "local_role";
        }
        else
        {
            state.has_authority_source = "unavailable";
        }
    }

    auto true_flight_refresh_read_only_observer(
        TrueFlightRuntime& state,
        const std::atomic<bool>* cancelled = nullptr) -> bool
    {
        TrueFlightResolvedObjects objects{};
        std::string failure{};
        if (!true_flight_resolve_objects(state, objects, failure))
        {
            state.waiting_for_pawn = true;
            state.last_error = failure;
            true_flight_reset_observer_truth(state, true);
            return false;
        }
        if (state.world != objects.world || state.pawn != objects.pawn)
        {
            true_flight_reset_observer_truth(state, true);
        }
        state.world = objects.world;
        state.controller = objects.controller;
        state.pawn = objects.pawn;
        state.mover = objects.mover;
        state.get_mode_name_function = state.reflection.find_function(state.mover, "GetMovementModeName");
        state.get_location_function = state.reflection.find_function(state.pawn, "K2_GetActorLocation");
        state.get_velocity_function = state.reflection.find_function(state.mover, "GetVelocity");
        state.waiting_for_pawn = false;
        true_flight_sample_telemetry(state);
        true_flight_sample_observed_pawns(state, cancelled);
        return true;
    }

    auto true_flight_bind_pawn(TrueFlightRuntime& state,
                               const TrueFlightResolvedObjects& objects,
                               std::string& failure) -> bool
    {
        if (state.world != objects.world || state.pawn != objects.pawn)
        {
            true_flight_reset_observer_truth(state, true);
        }
        state.world = objects.world;
        state.controller = objects.controller;
        state.pawn = objects.pawn;
        state.mover = objects.mover;
        state.schema_valid = false;
        state.input_schema_valid = false;
        state.move_ment_schema_valid = false;
        state.fname_conversion_schema_valid = false;
        state.network_backend_ready = false;
        state.network_backend_schema_valid = false;
        state.network_component_vtable_hook_installed = false;
        state.network_session_schema_valid = false;
        state.network_session_detected = false;
        state.pawn_vtable_hook_installed = false;
        state.default_input_valid = false;
        state.default_input_vtable = 0;
        state.network_backend = 0;
        state.network_physics_component = 0;
        state.net_driver = 0;
        state.net_driver_class = 0;
        state.world_net_driver_property = 0;
        state.server_receive_input_data_function = 0;
        state.on_rep_set_replicated_inputs_function = 0;
        state.on_rep_set_replicated_states_function = 0;
        state.network_backend_kind.clear();
        true_flight_publish_network_backend_truth(state);
        true_flight_publish_network_session_truth(state);
        true_flight_reset_network_transport_evidence();
        state.get_mode_name_function = state.reflection.find_function(state.mover, "GetMovementModeName");
        state.get_location_function = state.reflection.find_function(state.pawn, "K2_GetActorLocation");
        state.get_velocity_function = state.reflection.find_function(state.mover, "GetVelocity");
        if (!state.get_mode_name_function ||
            !true_flight_call_name_function(state,
                                            state.mover,
                                            state.get_mode_name_function,
                                            state.original_name,
                                            failure))
        {
            failure = failure.empty() ? "get_movement_mode_name_failed" : failure;
            return false;
        }
        state.original_name_valid = true;
        state.observed_name = state.original_name;
        state.observed_name_valid = true;
        if (!true_flight_construct_flying_name(state, failure) ||
            !true_flight_validate_movement_schema(state, failure) ||
            !true_flight_validate_input_schema(state, failure) ||
            !true_flight_validate_network_session_schema(state, failure) ||
            !true_flight_validate_network_backend_schema(state, failure))
        {
            return false;
        }
        if (!install_process_event_vtable_hook_for_object(state.pawn, failure))
        {
            return false;
        }
        state.pawn_vtable_hook_installed = true;
        if (!install_process_event_vtable_hook_for_object(state.network_physics_component,
                                                          failure))
        {
            failure = "network_component_hook_failed:" + failure;
            return false;
        }
        state.network_component_vtable_hook_installed = true;
        state.schema_valid = true;
        true_flight_sample_telemetry(state);
        return true;
    }

    auto true_flight_game_has_focus() -> bool
    {
        const auto foreground = GetForegroundWindow();
        if (!foreground)
        {
            return false;
        }
        DWORD process_id = 0;
        GetWindowThreadProcessId(foreground, &process_id);
        return process_id == GetCurrentProcessId();
    }

    auto true_flight_key_axis(int positive_key, int negative_key) -> double
    {
        const double positive = (GetAsyncKeyState(positive_key) & 0x8000) != 0 ? 1.0 : 0.0;
        const double negative = (GetAsyncKeyState(negative_key) & 0x8000) != 0 ? 1.0 : 0.0;
        return positive - negative;
    }

    auto true_flight_publish_restore_truth(const TrueFlightRuntime& state) noexcept -> void
    {
        g_true_flight_restore_confirmed.store(state.restore_confirmed,
                                              std::memory_order_release);
        g_true_flight_restore_unconfirmed.store(state.restore_unconfirmed,
                                                std::memory_order_release);
    }

    auto true_flight_begin_restore(TrueFlightRuntime& state, const std::string& reason) -> void
    {
        true_flight_reset_network_transport_evidence();
        state.enabled = false;
        state.waiting_for_pawn = false;
        state.last_restore_reason = reason;
        state.restore_started_tick_ms = GetTickCount64();
        state.patched_restore_frames = 0;
        state.restore_confirmed = false;
        state.restore_unconfirmed = false;
        state.restoring = state.original_name_valid && live_uobject_not_destroyed(state.pawn) &&
                          state.move_ment_schema_valid && state.input_schema_valid;
        if (!state.restoring)
        {
            state.restore_unconfirmed = true;
        }
        true_flight_publish_restore_truth(state);
        g_true_flight_enabled.store(false, std::memory_order_release);
        g_true_flight_restoring.store(state.restoring, std::memory_order_release);
        g_true_flight_runtime_required.store(state.restoring, std::memory_order_release);
        if (state.move_ment_schema_valid && live_uobject_not_destroyed(state.pawn))
        {
            std::string ignored{};
            true_flight_call_movement(state, 0.0, 0.0, 0.0, ignored);
        }
    }

    auto true_flight_finish_restore(TrueFlightRuntime& state) -> void
    {
        true_flight_publish_restore_truth(state);
        state.enabled = false;
        state.restoring = false;
        state.waiting_for_pawn = false;
        g_true_flight_enabled.store(false, std::memory_order_release);
        g_true_flight_restoring.store(false, std::memory_order_release);
        g_true_flight_runtime_required.store(false, std::memory_order_release);
        if (state.maintenance_timer)
        {
            KillTimer(nullptr, state.maintenance_timer);
            state.maintenance_timer = 0;
        }
        uninstall_message_hook_if_idle();
    }

    auto true_flight_fail_to_restore(TrueFlightRuntime& state, const std::string& failure) -> void
    {
        state.last_error = failure;
        ++state.rejected_input_frames;
        if (state.restoring)
        {
            // A failed write/validation while restoring cannot make progress by
            // leaving the runtime latched in `restoring` forever.  Stop touching
            // produced input, preserve the failed truth for shutdown/UI, and
            // release the dispatch lane.  A later enable must perform a fresh,
            // fully validated bind before it can commit again.
            state.restore_confirmed = false;
            state.restore_unconfirmed = true;
            true_flight_publish_restore_truth(state);
            true_flight_finish_restore(state);
            return;
        }
        if (state.enabled)
        {
            true_flight_begin_restore(state, failure);
        }
    }

    auto true_flight_find_default_input_in_collection(TrueFlightRuntime& state,
                                                       std::uintptr_t collection_address,
                                                       bool allow_vtable_discovery,
                                                       std::uintptr_t& default_input,
                                                       std::string& failure) -> bool
    {
        default_input = 0;
        if (!collection_address || !state.input_schema_valid ||
            state.suggested_mode_offset < 0 || state.move_input_offset < 0)
        {
            failure = "default_input_unidentified:collection_schema_unavailable";
            return false;
        }
        TrueFlightArrayHeader collection{};
        if (!safe_copy(&collection,
                       reinterpret_cast<const void*>(collection_address),
                       sizeof(collection)) ||
            !collection.data || address_in_main_module(collection.data) ||
            !runtime_contract::true_flight_collection_header_valid(collection.num,
                                                                     collection.max))
        {
            failure = "default_input_unidentified:collection_header_invalid";
            return false;
        }

        // Collection ordering is not an ABI. Scan the whole bounded collection
        // and require one structural candidate before learning its exact
        // vtable. Subsequent serialized histories must contain exactly one
        // entry with that learned vtable as well.
        std::uintptr_t selected_input = 0;
        std::uintptr_t selected_vtable = 0;
        int matching_entries = 0;
        for (int index = collection.num - 1; index >= 0; --index)
        {
            TrueFlightSharedPointer candidate{};
            const auto entry = collection.data +
                               static_cast<std::uintptr_t>(index) *
                                   sizeof(TrueFlightSharedPointer);
            if (!safe_copy(&candidate,
                           reinterpret_cast<const void*>(entry),
                           sizeof(candidate)) ||
                !candidate.object || !candidate.controller ||
                address_in_main_module(candidate.object) ||
                address_in_main_module(candidate.controller))
            {
                continue;
            }
            const auto vtable = safe_read<std::uintptr_t>(candidate.object);
            const auto first_virtual = safe_read<std::uintptr_t>(vtable);
            if (!address_in_main_module(vtable) ||
                !address_in_main_module_code(first_virtual) ||
                (state.default_input_vtable && state.default_input_vtable != vtable) ||
                (!state.default_input_vtable && !allow_vtable_discovery))
            {
                continue;
            }
            TrueFlightFName current_name{};
            sdk::FVector move_input{};
            if (!safe_copy(&current_name,
                           reinterpret_cast<const void*>(candidate.object +
                                                         state.suggested_mode_offset),
                           sizeof(current_name)) ||
                !safe_copy(&move_input,
                           reinterpret_cast<const void*>(candidate.object +
                                                         state.move_input_offset),
                           sizeof(move_input)) ||
                !true_flight_fname_storage_valid(state, current_name) ||
                !runtime_contract::true_flight_mover_vector_valid(move_input.X,
                                                                   move_input.Y,
                                                                   move_input.Z))
            {
                continue;
            }
            ++matching_entries;
            selected_input = candidate.object;
            selected_vtable = vtable;
            if (matching_entries > 1)
            {
                break;
            }
        }
        if (runtime_contract::true_flight_collection_candidate_is_unique(
                matching_entries))
        {
            if (!state.default_input_vtable)
            {
                state.default_input_vtable = selected_vtable;
            }
            default_input = selected_input;
            return true;
        }
        if (matching_entries > 1)
        {
            failure = "default_input_unidentified:typed_entry_ambiguous";
            return false;
        }
        failure = "default_input_unidentified:typed_entry_not_found";
        return false;
    }

    auto true_flight_validate_default_input(TrueFlightRuntime& state,
                                            std::uint8_t* params,
                                            std::uintptr_t& default_input,
                                            std::string& failure) -> bool
    {
        state.default_input_valid = false;
        default_input = 0;
        if (!params || !state.input_schema_valid || state.return_cmd_offset < 0 ||
            state.input_collection_offset < 0)
        {
            failure = "input_command_schema_unavailable";
            return false;
        }
        const auto collection_address = reinterpret_cast<std::uintptr_t>(params) +
                                        static_cast<std::uintptr_t>(state.return_cmd_offset) +
                                        static_cast<std::uintptr_t>(state.input_collection_offset);
        if (!true_flight_find_default_input_in_collection(state,
                                                          collection_address,
                                                          true,
                                                          default_input,
                                                          failure))
        {
            return false;
        }
        state.default_input_valid = true;
        return true;
    }

    auto true_flight_before_on_produce_input(void* object, void* function, void* params) -> void
    {
        auto& state = g_true_flight;
        if ((!state.enabled && !state.restoring) || !state.schema_valid ||
            reinterpret_cast<std::uintptr_t>(object) != state.pawn ||
            reinterpret_cast<std::uintptr_t>(function) != state.on_produce_input_function || !params ||
            GetCurrentThreadId() != g_game_thread_id.load(std::memory_order_acquire))
        {
            return;
        }

        std::string failure{};
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        const bool applying_flight = state.enabled;
        if (applying_flight && true_flight_game_has_focus())
        {
            x = true_flight_key_axis('D', 'A');
            y = true_flight_key_axis('W', 'S');
            const bool control_down = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 ||
                                      (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 ||
                                      (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
            z = ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0 ? 1.0 : 0.0) -
                (control_down ? 1.0 : 0.0);
        }
        if (!true_flight_call_movement(state, x, y, z, failure))
        {
            true_flight_fail_to_restore(state, failure);
        }
    }

    auto true_flight_after_on_produce_input(void* object, void* function, void* params) -> void
    {
        auto& state = g_true_flight;
        if ((!state.enabled && !state.restoring) || !state.schema_valid ||
            reinterpret_cast<std::uintptr_t>(object) != state.pawn ||
            reinterpret_cast<std::uintptr_t>(function) != state.on_produce_input_function || !params ||
            GetCurrentThreadId() != g_game_thread_id.load(std::memory_order_acquire))
        {
            return;
        }

        std::uintptr_t default_input = 0;
        std::string failure{};
        if (!true_flight_validate_default_input(state,
                                                reinterpret_cast<std::uint8_t*>(params),
                                                default_input,
                                                failure))
        {
            true_flight_fail_to_restore(state, failure);
            std::string ignored{};
            true_flight_call_movement(state, 0.0, 0.0, 0.0, ignored);
            return;
        }

        const bool applying_flight = state.enabled;
        const auto& target_name = applying_flight ? state.flying_name : state.original_name;
        if (!safe_copy(reinterpret_cast<void*>(default_input + state.suggested_mode_offset),
                       &target_name,
                       sizeof(target_name)))
        {
            true_flight_fail_to_restore(state, "suggested_movement_mode_write_failed");
            std::string ignored{};
            true_flight_call_movement(state, 0.0, 0.0, 0.0, ignored);
            return;
        }
        ++state.patched_input_frames;
        if (applying_flight)
        {
            ++state.patched_flying_frames;
            g_true_flight_flying_input_patched.store(true,
                                                      std::memory_order_release);
        }
        else
        {
            ++state.patched_restore_frames;
        }
    }

    auto true_flight_validated_history_header(std::uintptr_t history_address,
                                              int element_size,
                                              TrueFlightRewindHistoryHeader& header) -> bool
    {
        header = {};
        if (!history_address || address_in_main_module(history_address) ||
            element_size <= 0 || element_size > 0x1000 ||
            !safe_copy(&header,
                       reinterpret_cast<const void*>(history_address),
                       sizeof(header)) ||
            header.is_local_history > 1 || header.incremental > 1 ||
            !address_in_main_module(header.vtable) ||
            !address_in_main_module_code(safe_read<std::uintptr_t>(header.vtable)) ||
            !header.data_history.data || address_in_main_module(header.data_history.data) ||
            !runtime_contract::true_flight_rewind_history_header_valid(
                header.data_history.num,
                header.data_history.max,
                header.num_frames,
                header.latest_frame,
                header.current_frame,
                header.current_index))
        {
            return false;
        }
        const auto byte_count = static_cast<std::uint64_t>(header.data_history.num) *
                                static_cast<std::uint64_t>(element_size);
        if (!byte_count || byte_count > 0x100000ULL ||
            header.data_history.data >
                std::numeric_limits<std::uintptr_t>::max() - byte_count)
        {
            return false;
        }
        std::uint8_t first = 0;
        std::uint8_t last = 0;
        return safe_copy(&first,
                         reinterpret_cast<const void*>(header.data_history.data),
                         sizeof(first)) &&
               safe_copy(&last,
                         reinterpret_cast<const void*>(header.data_history.data +
                                                       byte_count - 1),
                         sizeof(last));
    }

    auto true_flight_validated_proxy_history(const TrueFlightRuntime& state,
                                             std::uintptr_t proxy_address,
                                             int element_size,
                                             TrueFlightRewindHistoryHeader& history) -> bool
    {
        TrueFlightNetworkPhysicsProxyHeader proxy{};
        return proxy_address &&
               safe_copy(&proxy,
                         reinterpret_cast<const void*>(proxy_address),
                         sizeof(proxy)) &&
               proxy.owner == state.network_physics_component &&
               proxy.delta_serialization_issue == 0 &&
               true_flight_validated_history_header(proxy.history,
                                                    element_size,
                                                    history);
    }

    auto true_flight_read_network_data_frame(const TrueFlightRuntime& state,
                                             std::uintptr_t entry,
                                             int& server_frame,
                                             int& local_frame) -> bool
    {
        server_frame = -1;
        local_frame = -1;
        std::uint8_t flags[3]{};
        constexpr int MaximumReasonablePhysicsFrame = 1'500'000'000;
        return state.network_payload_schema_valid && entry &&
               state.network_data_server_frame_offset == 0x08 &&
               state.network_data_local_frame_offset == 0x0C &&
               safe_copy(&server_frame,
                         reinterpret_cast<const void*>(entry +
                                                       state.network_data_server_frame_offset),
                         sizeof(server_frame)) &&
               safe_copy(&local_frame,
                         reinterpret_cast<const void*>(entry +
                                                       state.network_data_local_frame_offset),
                         sizeof(local_frame)) &&
               safe_copy(flags,
                         reinterpret_cast<const void*>(entry + 0x10),
                         sizeof(flags)) &&
               server_frame >= 0 && server_frame <= MaximumReasonablePhysicsFrame &&
               local_frame >= 0 && local_frame <= MaximumReasonablePhysicsFrame &&
               flags[0] <= 1 && flags[1] <= 1 && flags[2] <= 1;
    }

    auto true_flight_classify_outbound_history(TrueFlightRuntime& state,
                                                std::uintptr_t proxy_address,
                                                int& observed_server_frame)
        -> runtime_contract::TrueFlightOutboundHistoryObservation
    {
        observed_server_frame = -1;
        if (!state.network_payload_schema_valid || !state.flying_name_valid ||
            !state.default_input_vtable ||
            state.network_input_entry_size != TrueFlightNetworkPhysicsMoverInputsSize ||
            state.network_input_context_offset != 0x28 ||
            state.input_collection_offset != 0)
        {
            return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
        }
        TrueFlightRewindHistoryHeader history{};
        if (!true_flight_validated_proxy_history(state,
                                                 proxy_address,
                                                 state.network_input_entry_size,
                                                 history))
        {
            return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
        }
        int maximum_local_frame = -1;
        int current_entry_count = 0;
        std::uintptr_t current_entry = 0;
        for (int index = 0; index < history.data_history.num; ++index)
        {
            const auto entry = history.data_history.data +
                               static_cast<std::uintptr_t>(index) *
                                   static_cast<std::uintptr_t>(state.network_input_entry_size);
            int server_frame = -1;
            int local_frame = -1;
            if (!true_flight_read_network_data_frame(state,
                                                     entry,
                                                     server_frame,
                                                     local_frame))
            {
                return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
            }
            maximum_local_frame = std::max(maximum_local_frame, local_frame);
            if (local_frame == history.latest_frame)
            {
                ++current_entry_count;
                current_entry = entry;
                observed_server_frame = server_frame;
            }
        }
        if (!runtime_contract::true_flight_latest_history_entry_is_unique(
                maximum_local_frame,
                history.latest_frame,
                current_entry_count) ||
            !current_entry || observed_server_frame < 0)
        {
            observed_server_frame = -1;
            return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
        }

        // Retained ring entries are not causal evidence and may legitimately
        // contain holes or older collection shapes. Parse only the unique
        // entry whose LocalFrame equals LatestFrame.
        std::uintptr_t default_input = 0;
        std::string failure{};
        if (!true_flight_find_default_input_in_collection(
                state,
                current_entry +
                    static_cast<std::uintptr_t>(state.network_input_context_offset) +
                    static_cast<std::uintptr_t>(state.input_collection_offset),
                false,
                default_input,
                failure))
        {
            observed_server_frame = -1;
            return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
        }
        TrueFlightFName mode{};
        if (!safe_copy(&mode,
                       reinterpret_cast<const void*>(default_input +
                                                     state.suggested_mode_offset),
                       sizeof(mode)) ||
            !true_flight_fname_storage_valid(state, mode))
        {
            observed_server_frame = -1;
            return runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
        }
        const bool mode_matches =
            mode.comparison_index == state.flying_name.comparison_index &&
            mode.number == state.flying_name.number;
        return runtime_contract::true_flight_outbound_marker_is_current(
                   mode_matches,
                   history.latest_frame,
                   history.latest_frame)
                   ? runtime_contract::TrueFlightOutboundHistoryObservation::ValidatedFlying
                   : runtime_contract::TrueFlightOutboundHistoryObservation::ValidatedNonFlying;
    }

    auto true_flight_find_authoritative_flying_frame(
        TrueFlightRuntime& state,
        std::uintptr_t proxy_address,
        int& flying_server_frame) -> bool
    {
        flying_server_frame = -1;
        if (!state.network_payload_schema_valid || !state.flying_name_valid ||
            state.network_state_entry_size != TrueFlightNetworkPhysicsMoverStateSize ||
            state.network_state_sync_context_offset != 0x28 ||
            state.network_state_mode_offset != 0)
        {
            return false;
        }
        TrueFlightRewindHistoryHeader history{};
        if (!true_flight_validated_proxy_history(state,
                                                 proxy_address,
                                                 state.network_state_entry_size,
                                                 history))
        {
            return false;
        }
        int maximum_local_frame = -1;
        int current_entry_count = 0;
        std::uintptr_t current_entry = 0;
        for (int index = 0; index < history.data_history.num; ++index)
        {
            const auto entry = history.data_history.data +
                               static_cast<std::uintptr_t>(index) *
                                   static_cast<std::uintptr_t>(state.network_state_entry_size);
            int server_frame = -1;
            int local_frame = -1;
            if (!true_flight_read_network_data_frame(state,
                                                     entry,
                                                     server_frame,
                                                     local_frame))
            {
                return false;
            }
            maximum_local_frame = std::max(maximum_local_frame, local_frame);
            if (local_frame == history.latest_frame)
            {
                ++current_entry_count;
                current_entry = entry;
                flying_server_frame = server_frame;
            }
        }
        if (!runtime_contract::true_flight_latest_history_entry_is_unique(
                maximum_local_frame,
                history.latest_frame,
                current_entry_count) ||
            !current_entry || flying_server_frame < 0)
        {
            flying_server_frame = -1;
            return false;
        }
        TrueFlightFName mode{};
        const auto mode_address = current_entry +
                                  static_cast<std::uintptr_t>(
                                      state.network_state_sync_context_offset) +
                                  static_cast<std::uintptr_t>(
                                      state.network_state_mode_offset);
        if (!safe_copy(&mode,
                       reinterpret_cast<const void*>(mode_address),
                       sizeof(mode)) ||
            !true_flight_fname_storage_valid(state, mode))
        {
            flying_server_frame = -1;
            return false;
        }
        return mode.comparison_index == state.flying_name.comparison_index &&
               mode.number == state.flying_name.number;
    }

    auto true_flight_publish_epoch_marker(std::atomic<int>& destination,
                                          int frame) noexcept -> void
    {
        int empty = -1;
        destination.compare_exchange_strong(empty,
                                            frame,
                                            std::memory_order_acq_rel,
                                            std::memory_order_acquire);
    }

    auto true_flight_network_observation_eligible(const TrueFlightRuntime& state,
                                                   void* object,
                                                   void* function) noexcept -> bool
    {
        return state.enabled && !state.restoring &&
               state.network_backend_schema_valid &&
               state.network_session_detected &&
               state.network_component_vtable_hook_installed &&
               reinterpret_cast<std::uintptr_t>(object) ==
                   state.network_physics_component &&
               function &&
               GetCurrentThreadId() == g_game_thread_id.load(std::memory_order_acquire) &&
               g_true_flight_flying_input_patched.load(std::memory_order_acquire);
    }

    struct TrueFlightNetworkCallObservation
    {
        std::uintptr_t object{0};
        std::uintptr_t function{0};
        bool authoritative_notify_eligible{false};
        bool authoritative_flying_snapshot_valid{false};
        int authoritative_flying_server_frame{-1};
    };

    constexpr std::size_t TrueFlightMaximumNestedNetworkObservations = 32;
    thread_local std::array<TrueFlightNetworkCallObservation,
                            TrueFlightMaximumNestedNetworkObservations>
        g_true_flight_network_call_observations{};
    thread_local std::size_t g_true_flight_network_call_observation_depth{0};
    thread_local std::size_t g_true_flight_network_call_observation_overflow{0};

    auto true_flight_begin_network_call_observation(void* object,
                                                     void* function) noexcept
        -> TrueFlightNetworkCallObservation*
    {
        if (g_true_flight_network_call_observation_overflow != 0 ||
            g_true_flight_network_call_observation_depth >=
                TrueFlightMaximumNestedNetworkObservations)
        {
            ++g_true_flight_network_call_observation_overflow;
            return nullptr;
        }
        auto& observation = g_true_flight_network_call_observations[
            g_true_flight_network_call_observation_depth++];
        observation = {};
        observation.object = reinterpret_cast<std::uintptr_t>(object);
        observation.function = reinterpret_cast<std::uintptr_t>(function);
        return &observation;
    }

    auto true_flight_take_network_call_observation(
        void* object,
        void* function,
        TrueFlightNetworkCallObservation& observation) noexcept -> bool
    {
        observation = {};
        if (g_true_flight_network_call_observation_overflow != 0)
        {
            --g_true_flight_network_call_observation_overflow;
            return false;
        }
        if (g_true_flight_network_call_observation_depth == 0)
        {
            return false;
        }
        auto& stored = g_true_flight_network_call_observations[
            --g_true_flight_network_call_observation_depth];
        observation = stored;
        stored = {};
        if (observation.object != reinterpret_cast<std::uintptr_t>(object) ||
            observation.function != reinterpret_cast<std::uintptr_t>(function))
        {
            // A mismatched callback boundary makes the remaining stack
            // untrustworthy. Drop it rather than associating evidence with a
            // different ProcessEvent invocation.
            g_true_flight_network_call_observation_depth = 0;
            return false;
        }
        return true;
    }

    auto true_flight_observe_network_before_noexcept(void* object,
                                                      void* function,
                                                      void* params) noexcept -> void
    {
        auto* call_observation = true_flight_begin_network_call_observation(object,
                                                                            function);
        try
        {
            const auto& state = g_true_flight;
            if (!true_flight_network_observation_eligible(state, object, function))
            {
                return;
            }
            const auto function_address = reinterpret_cast<std::uintptr_t>(function);
            if (function_address == state.on_rep_set_replicated_states_function)
            {
                if (call_observation)
                {
                    call_observation->authoritative_notify_eligible = true;
                    const auto replicated_states_offset = prop_offset(
                        state.replicated_states_property);
                    if (replicated_states_offset >= 0)
                    {
                        const auto proxy_address = state.network_physics_component +
                            static_cast<std::uintptr_t>(replicated_states_offset);
                        call_observation->authoritative_flying_snapshot_valid =
                            true_flight_find_authoritative_flying_frame(
                                g_true_flight,
                                proxy_address,
                                call_observation->authoritative_flying_server_frame);
                    }
                }
                return;
            }
            if (function_address != state.server_receive_input_data_function)
            {
                return;
            }
            g_true_flight_server_receive_input_calls.fetch_add(1,
                                                                std::memory_order_acq_rel);
            // Reaching ProcessEvent for this exact NetServer UFunction proves
            // submission into UE's outbound transport path, not server receipt.
            g_true_flight_network_transport_observed.store(true,
                                                            std::memory_order_release);
            int observed_server_frame = -1;
            const auto outbound_observation = params
                ? true_flight_classify_outbound_history(
                      g_true_flight,
                      reinterpret_cast<std::uintptr_t>(params),
                      observed_server_frame)
                : runtime_contract::TrueFlightOutboundHistoryObservation::Unreadable;
            if (outbound_observation ==
                runtime_contract::TrueFlightOutboundHistoryObservation::ValidatedFlying)
            {
                true_flight_publish_epoch_marker(
                    g_true_flight_outbound_flying_server_frame,
                    observed_server_frame);
                g_true_flight_exact_flying_input_submitted.store(
                    true,
                    std::memory_order_release);
            }
            else if (runtime_contract::true_flight_outbound_observation_withdraws_epoch(
                         outbound_observation,
                         observed_server_frame,
                         g_true_flight_outbound_flying_server_frame.load(
                             std::memory_order_acquire)))
            {
                // Only a fully parsed, causally newer non-Flying command
                // withdraws an established epoch. An unreadable proxy is
                // absence of evidence and must not erase a valid marker.
                g_true_flight_exact_flying_input_submitted.store(
                    false,
                    std::memory_order_release);
                g_true_flight_remote_server_mode_confirmed.store(
                    false,
                    std::memory_order_release);
                g_true_flight_outbound_flying_server_frame.store(
                    -1,
                    std::memory_order_release);
                g_true_flight_authoritative_flying_server_frame.store(
                    -1,
                    std::memory_order_release);
                g_true_flight_authoritative_confirmation_tick_ms.store(
                    0,
                    std::memory_order_release);
            }
        }
        catch (...)
        {
        }
    }

    auto true_flight_observe_network_after_noexcept(void* object,
                                                     void* function) noexcept -> void
    {
        TrueFlightNetworkCallObservation call_observation{};
        const bool call_observation_matches =
            true_flight_take_network_call_observation(object,
                                                       function,
                                                       call_observation);
        try
        {
            const auto& state = g_true_flight;
            if (!call_observation_matches ||
                !true_flight_network_observation_eligible(state, object, function) ||
                !g_true_flight_network_transport_observed.load(
                    std::memory_order_acquire))
            {
                return;
            }
            const auto function_address = reinterpret_cast<std::uintptr_t>(function);
            if (function_address == state.on_rep_set_replicated_inputs_function)
            {
                g_true_flight_on_rep_inputs_calls.fetch_add(1,
                                                            std::memory_order_acq_rel);
                // ReplicatedInputs is owner-only and contains only input frames
                // the server marked altered. It is a correction signal, not an
                // acknowledgement of an unmodified Flying request.
                g_true_flight_server_input_correction_observed.store(
                    true,
                    std::memory_order_release);
            }
            else if (function_address == state.on_rep_set_replicated_states_function)
            {
                if (!call_observation.authoritative_notify_eligible)
                {
                    return;
                }
                g_true_flight_on_rep_states_calls.fetch_add(1,
                                                            std::memory_order_acq_rel);
                // A completed replicated-state notification is evidence of a
                // remote reply, but not proof the server accepted Flying.
                g_true_flight_server_reply_observed.store(true,
                                                           std::memory_order_release);
                // Every newer authoritative state replaces the former claim.
                // A mode mismatch, corrupt history, or older causal frame must
                // withdraw online verification rather than leave it latched.
                g_true_flight_remote_server_mode_confirmed.store(
                    false,
                    std::memory_order_release);
                g_true_flight_authoritative_flying_server_frame.store(
                    -1,
                    std::memory_order_release);
                g_true_flight_authoritative_confirmation_tick_ms.store(
                    0,
                    std::memory_order_release);
                if (!call_observation.authoritative_flying_snapshot_valid)
                {
                    return;
                }
                const int authoritative_flying_frame =
                    call_observation.authoritative_flying_server_frame;
                g_true_flight_authoritative_flying_server_frame.store(
                    authoritative_flying_frame,
                    std::memory_order_release);
                const int outbound_flying_frame =
                    g_true_flight_outbound_flying_server_frame.load(
                        std::memory_order_acquire);
                const bool remote_confirmed =
                    runtime_contract::true_flight_remote_server_mode_confirmed(
                        state.enabled,
                        state.restoring,
                        state.network_session_detected,
                        state.network_backend_ready,
                        state.network_payload_schema_valid,
                        g_true_flight_flying_input_patched.load(
                            std::memory_order_acquire),
                        g_true_flight_exact_flying_input_submitted.load(
                            std::memory_order_acquire),
                        g_true_flight_network_transport_observed.load(
                            std::memory_order_acquire),
                        true,
                        state.has_authority_available,
                        state.has_authority,
                        true,
                        true,
                        outbound_flying_frame,
                        authoritative_flying_frame);
                if (remote_confirmed)
                {
                    g_true_flight_authoritative_confirmation_tick_ms.store(
                        GetTickCount64(),
                        std::memory_order_release);
                    g_true_flight_remote_server_mode_confirmed.store(
                        true,
                        std::memory_order_release);
                }
            }
        }
        catch (...)
        {
        }
    }

    auto true_flight_observe_network_before_seh_guarded(void* object,
                                                         void* function,
                                                         void* params) noexcept -> void
    {
        __try
        {
            true_flight_observe_network_before_noexcept(object, function, params);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            // Observation must never alter the independent input-mutation
            // lifecycle or prevent forwarding the original UE event.
        }
    }

    auto true_flight_observe_network_after_seh_guarded(void* object,
                                                        void* function) noexcept -> void
    {
        __try
        {
            true_flight_observe_network_after_noexcept(object, function);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }

    auto true_flight_hot_path_exception_fail_closed() noexcept -> void
    {
        auto& state = g_true_flight;
        const bool failed_while_restoring = state.restoring;
        state.enabled = false;
        state.restore_confirmed = false;
        if (failed_while_restoring)
        {
            // This is the noexcept/SEH-adjacent counterpart of
            // true_flight_fail_to_restore.  Avoid locks and allocations here;
            // publish terminal unconfirmed state directly so repeated hot-path
            // exceptions cannot keep the hook's runtime lease alive forever.
            state.restoring = false;
            state.restore_unconfirmed = true;
            state.waiting_for_pawn = false;
            true_flight_publish_restore_truth(state);
            g_true_flight_enabled.store(false, std::memory_order_release);
            g_true_flight_restoring.store(false, std::memory_order_release);
            g_true_flight_runtime_required.store(false, std::memory_order_release);
            if (state.maintenance_timer)
            {
                KillTimer(nullptr, state.maintenance_timer);
                state.maintenance_timer = 0;
            }
            return;
        }
        const bool can_restore = state.schema_valid && state.original_name_valid &&
                                 live_uobject_not_destroyed(state.pawn);
        state.restoring = can_restore;
        state.restore_unconfirmed = !can_restore;
        true_flight_publish_restore_truth(state);
        state.restore_started_tick_ms = GetTickCount64();
        state.patched_restore_frames = 0;
        g_true_flight_enabled.store(false, std::memory_order_release);
        g_true_flight_restoring.store(can_restore, std::memory_order_release);
        g_true_flight_runtime_required.store(can_restore, std::memory_order_release);
    }

    auto true_flight_before_on_produce_input_noexcept(void* object,
                                                       void* function,
                                                       void* params) noexcept -> void
    {
        try
        {
            true_flight_before_on_produce_input(object, function, params);
        }
        catch (...)
        {
            true_flight_hot_path_exception_fail_closed();
        }
    }

    auto true_flight_after_on_produce_input_noexcept(void* object,
                                                      void* function,
                                                      void* params) noexcept -> void
    {
        try
        {
            true_flight_after_on_produce_input(object, function, params);
        }
        catch (...)
        {
            true_flight_hot_path_exception_fail_closed();
        }
    }

    auto true_flight_before_on_produce_input_seh_guarded(void* object,
                                                          void* function,
                                                          void* params) noexcept -> void
    {
        bool seh_faulted = false;
        __try
        {
            true_flight_before_on_produce_input_noexcept(object, function, params);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            seh_faulted = true;
        }
        if (seh_faulted)
        {
            true_flight_hot_path_exception_fail_closed();
        }
    }

    auto true_flight_after_on_produce_input_seh_guarded(void* object,
                                                         void* function,
                                                         void* params) noexcept -> void
    {
        bool seh_faulted = false;
        __try
        {
            true_flight_after_on_produce_input_noexcept(object, function, params);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            seh_faulted = true;
        }
        if (seh_faulted)
        {
            true_flight_hot_path_exception_fail_closed();
        }
    }

    auto true_flight_metadata(TrueFlightRuntime& state) -> std::string
    {
        const auto now = GetTickCount64();
        const auto heartbeat_age = state.heartbeat_tick_ms && now >= state.heartbeat_tick_ms
                                       ? now - state.heartbeat_tick_ms
                                       : 0;
        const auto original = state.original_name_valid
                                  ? true_flight_fname_text(state, state.original_name)
                                  : std::string{};
        const auto observed = state.observed_name_valid
                                  ? true_flight_fname_text(state, state.observed_name)
                                  : std::string{};
        const bool network_evidence_visible =
            runtime_contract::true_flight_network_evidence_visible(state.enabled,
                                                                    state.restoring) &&
            state.network_session_detected;
        const bool flying_input_patched = network_evidence_visible &&
            g_true_flight_flying_input_patched.load(std::memory_order_acquire);
        const bool network_transport_observed = network_evidence_visible &&
            g_true_flight_network_transport_observed.load(std::memory_order_acquire);
        const bool server_input_correction_observed = network_evidence_visible &&
            g_true_flight_server_input_correction_observed.load(
                std::memory_order_acquire);
        const bool server_reply_observed = network_evidence_visible &&
            g_true_flight_server_reply_observed.load(std::memory_order_acquire);
        const bool authority_available = state.has_authority_available;
        const bool cached_has_authority = authority_available && state.has_authority;
        const bool local_server_accepted =
            runtime_contract::true_flight_local_authority_mode_confirmed(
                state.enabled,
                state.restoring,
                state.network_session_detected,
                flying_input_patched,
                authority_available,
                cached_has_authority,
                state.observed_name_valid,
                state.observed_name.comparison_index,
                state.observed_name.number,
                state.flying_name_valid,
                state.flying_name.comparison_index,
                state.flying_name.number);
        const bool exact_flying_input_submitted = network_evidence_visible &&
            g_true_flight_exact_flying_input_submitted.load(std::memory_order_acquire);
        const int outbound_flying_server_frame = network_evidence_visible
                                                     ? g_true_flight_outbound_flying_server_frame.load(
                                                           std::memory_order_acquire)
                                                     : -1;
        const int authoritative_flying_server_frame = network_evidence_visible
                                                          ? g_true_flight_authoritative_flying_server_frame.load(
                                                                std::memory_order_acquire)
                                                          : -1;
        const auto authoritative_confirmation_tick = network_evidence_visible
                                                          ? g_true_flight_authoritative_confirmation_tick_ms.load(
                                                                std::memory_order_acquire)
                                                          : 0;
        const auto authoritative_confirmation_age =
            authoritative_confirmation_tick && now >= authoritative_confirmation_tick
                ? now - authoritative_confirmation_tick
                : 0;
        const bool authoritative_confirmation_fresh = network_evidence_visible &&
            runtime_contract::true_flight_heartbeat_lease_current(
                authoritative_confirmation_tick,
                now,
                TrueFlightRemoteConfirmationLeaseMs);
        const bool remote_server_accepted =
            g_true_flight_remote_server_mode_confirmed.load(std::memory_order_acquire) &&
            runtime_contract::true_flight_remote_server_mode_confirmed(
                state.enabled,
                state.restoring,
                state.network_session_detected,
                state.network_backend_ready,
                state.network_payload_schema_valid,
                flying_input_patched,
                exact_flying_input_submitted,
                network_transport_observed,
                server_reply_observed,
                authority_available,
                state.has_authority,
                true,
                authoritative_confirmation_fresh,
                outbound_flying_server_frame,
                authoritative_flying_server_frame);
        const bool server_accepted = local_server_accepted || remote_server_accepted;
        const bool online_verified = remote_server_accepted;
        const char* server_acceptance = local_server_accepted
                                            ? "local_authority_mode_confirmed"
                                            : (remote_server_accepted
                                                   ? "remote_server_mode_confirmed"
                                                   : (server_reply_observed
                                                          ? "remote_reply_observed_unconfirmed"
                                                          : "not_observed"));
        std::string metadata = "\"enabled\":" + std::string(json_bool(state.enabled));
        metadata += ",\"requested_enabled\":" + std::string(json_bool(state.enabled));
        metadata += ",\"restoring\":" + std::string(json_bool(state.restoring));
        metadata += ",\"waiting_for_pawn\":" + std::string(json_bool(state.waiting_for_pawn));
        metadata += ",\"replication_route\":\"mover_suggested_movement_mode_input\"";
        metadata += ",\"server_rpc_required\":false,\"server_rpc_used\":false";
        metadata += ",\"set_movement_mode_server_used\":false";
        metadata += ",\"teleport_used\":false,\"collision_bypass_used\":false";
        metadata += ",\"schema_valid\":" + std::string(json_bool(state.schema_valid));
        metadata += ",\"input_schema_valid\":" + std::string(json_bool(state.input_schema_valid));
        metadata += ",\"move_ment_schema_valid\":" + std::string(json_bool(state.move_ment_schema_valid));
        metadata += ",\"fname_conversion_schema_valid\":" +
                    std::string(json_bool(state.fname_conversion_schema_valid));
        metadata += ",\"message_hook_installed\":" +
                    std::string(json_bool(g_message_hook.load(std::memory_order_acquire) != nullptr));
        metadata += ",\"pawn_vtable_hook_installed\":" +
                    std::string(json_bool(state.pawn_vtable_hook_installed));
        metadata += ",\"observer_requires_pawn_vtable_hook\":false";
        metadata += ",\"default_input_valid\":" + std::string(json_bool(state.default_input_valid));
        metadata += ",\"original_mode\":\"" + json_escape(original) + "\"";
        metadata += ",\"observed_mode\":\"" + json_escape(observed) + "\"";
        metadata += ",\"observed_mode_scope\":\"local_prediction\"";
        metadata += ",\"online_verified\":" + std::string(json_bool(online_verified));
        metadata += ",\"authority_confirmation\":\"" +
                    std::string(server_acceptance) + "\"";
        metadata += ",\"network_backend_ready\":" +
                    std::string(json_bool(state.network_backend_ready));
        metadata += ",\"network_backend_schema_valid\":" +
                    std::string(json_bool(state.network_backend_schema_valid));
        metadata += ",\"network_payload_schema_valid\":" +
                    std::string(json_bool(state.network_payload_schema_valid));
        metadata += ",\"network_session_schema_valid\":" +
                    std::string(json_bool(state.network_session_schema_valid));
        metadata += ",\"network_session_detected\":" +
                    std::string(json_bool(state.network_session_detected));
        metadata += ",\"network_transport_observed\":" +
                    std::string(json_bool(network_transport_observed));
        metadata += ",\"server_input_correction_observed\":" +
                    std::string(json_bool(server_input_correction_observed));
        metadata += ",\"server_reply_observed\":" +
                    std::string(json_bool(server_reply_observed));
        metadata += ",\"server_accepted\":" +
                    std::string(json_bool(server_accepted));
        metadata += ",\"server_acceptance\":\"" +
                    std::string(server_acceptance) + "\"";
        metadata += ",\"flying_input_patched\":" +
                    std::string(json_bool(flying_input_patched));
        metadata += ",\"exact_flying_input_submitted\":" +
                    std::string(json_bool(exact_flying_input_submitted));
        metadata += ",\"outbound_flying_server_frame\":" +
                    std::to_string(outbound_flying_server_frame);
        metadata += ",\"authoritative_flying_server_frame\":" +
                    std::to_string(authoritative_flying_server_frame);
        metadata += ",\"authoritative_confirmation_fresh\":" +
                    std::string(json_bool(authoritative_confirmation_fresh));
        metadata += ",\"authoritative_confirmation_age_ms\":" +
                    std::to_string(authoritative_confirmation_age);
        metadata += ",\"authoritative_confirmation_lease_ms\":" +
                    std::to_string(TrueFlightRemoteConfirmationLeaseMs);
        metadata += ",\"restore_confirmed\":" + std::string(json_bool(state.restore_confirmed));
        metadata += ",\"restore_unconfirmed\":" + std::string(json_bool(state.restore_unconfirmed));
        metadata += ",\"patched_input_frames\":" + std::to_string(state.patched_input_frames);
        metadata += ",\"patched_flying_frames\":" + std::to_string(state.patched_flying_frames);
        metadata += ",\"patched_restore_frames\":" + std::to_string(state.patched_restore_frames);
        metadata += ",\"movement_calls\":" + std::to_string(state.movement_calls);
        metadata += ",\"zero_movement_calls\":" + std::to_string(state.zero_movement_calls);
        metadata += ",\"rejected_input_frames\":" + std::to_string(state.rejected_input_frames);
        metadata += ",\"heartbeat_age_ms\":" + std::to_string(heartbeat_age);
        metadata += ",\"heartbeat_lease_ms\":" + std::to_string(TrueFlightHeartbeatLeaseMs);
        metadata += ",\"pawn\":\"" + hex_address(state.pawn) + "\"";
        metadata += ",\"pawn_class\":\"" +
                    json_escape(state.reflection_ready ? state.reflection.class_name(state.pawn) : "") + "\"";
        metadata += ",\"mover\":\"" + hex_address(state.mover) + "\"";
        metadata += ",\"mover_class\":\"" +
                    json_escape(state.reflection_ready ? state.reflection.class_name(state.mover) : "") + "\"";
        metadata += ",\"network_backend_kind\":\"" +
                    json_escape(state.network_backend_kind) + "\"";
        metadata += ",\"network_backend\":\"" +
                    hex_address(state.network_backend) + "\"";
        metadata += ",\"network_backend_class\":\"" +
                    json_escape(state.reflection_ready
                                    ? state.reflection.class_name(state.network_backend)
                                    : "") + "\"";
        metadata += ",\"network_physics_component\":\"" +
                    hex_address(state.network_physics_component) + "\"";
        metadata += ",\"network_physics_component_class\":\"" +
                    json_escape(state.reflection_ready
                                    ? state.reflection.class_name(state.network_physics_component)
                                    : "") + "\"";
        metadata += ",\"net_driver\":\"" + hex_address(state.net_driver) + "\"";
        metadata += ",\"net_driver_class\":\"" +
                    json_escape(state.reflection_ready
                                    ? state.reflection.class_name(state.net_driver)
                                    : "") + "\"";
        metadata += ",\"network_component_vtable_hook_installed\":" +
                    std::string(json_bool(state.network_component_vtable_hook_installed));
        metadata += ",\"server_receive_input_data_function\":\"" +
                    hex_address(state.server_receive_input_data_function) + "\"";
        metadata += ",\"on_rep_set_replicated_inputs_function\":\"" +
                    hex_address(state.on_rep_set_replicated_inputs_function) + "\"";
        metadata += ",\"on_rep_set_replicated_states_function\":\"" +
                    hex_address(state.on_rep_set_replicated_states_function) + "\"";
        metadata += ",\"server_receive_input_calls\":" +
                    std::to_string(g_true_flight_server_receive_input_calls.load(
                        std::memory_order_acquire));
        metadata += ",\"on_rep_inputs_calls\":" +
                    std::to_string(g_true_flight_on_rep_inputs_calls.load(
                        std::memory_order_acquire));
        metadata += ",\"on_rep_states_calls\":" +
                    std::to_string(g_true_flight_on_rep_states_calls.load(
                        std::memory_order_acquire));
        metadata += ",\"has_authority_available\":" +
                    std::string(json_bool(state.has_authority_available));
        metadata += ",\"has_authority\":" + std::string(json_bool(state.has_authority));
        metadata += ",\"has_authority_source\":\"" +
                    json_escape(state.has_authority_source) + "\"";
        metadata += ",\"is_locally_controlled_available\":" +
                    std::string(json_bool(state.locally_controlled_available));
        metadata += ",\"is_locally_controlled\":" + std::string(json_bool(state.locally_controlled));
        metadata += ",\"correlation_id\":\"" +
                    json_escape(true_flight_correlation_id(state.player_id_available,
                                                           state.player_id,
                                                           state.player_name)) +
                    "\"";
        metadata += ",\"player_id_available\":" + std::string(json_bool(state.player_id_available));
        metadata += ",\"player_id\":" + std::to_string(state.player_id);
        metadata += ",\"player_name\":\"" + json_escape(state.player_name) + "\"";
        metadata += ",\"local_role_available\":" + std::string(json_bool(state.local_role_available));
        metadata += ",\"local_role\":" + std::to_string(static_cast<unsigned>(state.local_role));
        metadata += ",\"remote_role_available\":" + std::string(json_bool(state.remote_role_available));
        metadata += ",\"remote_role\":" + std::to_string(static_cast<unsigned>(state.remote_role));
        metadata += ",\"location_valid\":" + std::string(json_bool(state.location_valid));
        if (state.location_valid)
        {
            metadata += ",\"location_x\":" + std::to_string(state.location.X);
            metadata += ",\"location_y\":" + std::to_string(state.location.Y);
            metadata += ",\"location_z\":" + std::to_string(state.location.Z);
        }
        metadata += ",\"velocity_valid\":" + std::string(json_bool(state.velocity_valid));
        if (state.velocity_valid)
        {
            metadata += ",\"velocity_x\":" + std::to_string(state.velocity.X);
            metadata += ",\"velocity_y\":" + std::to_string(state.velocity.Y);
            metadata += ",\"velocity_z\":" + std::to_string(state.velocity.Z);
        }
        metadata += ",\"last_restore_reason\":\"" + json_escape(state.last_restore_reason) + "\"";
        metadata += ",\"last_error\":\"" + json_escape(state.last_error) + "\"";
        metadata += ",\"observed_pawns_count\":" + std::to_string(state.observed_pawns_count);
        metadata += ",\"observed_pawns_schema_valid\":" +
                    std::string(json_bool(state.observed_pawns_schema_valid));
        metadata += ",\"observed_pawns_scan_complete\":" +
                    std::string(json_bool(state.observed_scan_complete));
        metadata += ",\"observed_pawns_scan_cursor\":" +
                    std::to_string(state.observed_scan_cursor);
        metadata += ",\"observed_pawns_scan_total\":" +
                    std::to_string(state.observed_scan_total);
        metadata += ",\"observed_player_array_schema_valid\":" +
                    std::string(json_bool(state.observed_player_array_schema_valid));
        metadata += ",\"observed_player_array_count\":" +
                    std::to_string(state.observed_player_array_count);
        metadata += ",\"observed_pawns\":" + state.observed_pawns_json;
        return metadata;
    }

    auto true_flight_response(TrueFlightRuntime& state,
                              bool success,
                              const char* stage,
                              const std::string& message) -> std::string
    {
        return response_json(success,
                             stage,
                             0,
                             success ? 0 : 1,
                             message,
                             true_flight_metadata(state));
    }

    auto maintain_true_flight_on_game_thread_noexcept() noexcept -> void
    {
        try
        {
            maintain_true_flight_on_game_thread();
        }
        catch (...)
        {
            true_flight_hot_path_exception_fail_closed();
        }
    }

    void CALLBACK true_flight_maintenance_timer_proc(HWND, UINT, UINT_PTR, DWORD)
    {
        // Timer callbacks are another injected execution surface.  Count them
        // in the same rundown used for hook callbacks, and split C++/SEH
        // containment so /EHsc never lets a timer fault strand active flight.
        g_active_hook_callbacks.fetch_add(1, std::memory_order_acq_rel);
        bool seh_faulted = false;
        __try
        {
            maintain_true_flight_on_game_thread_noexcept();
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            seh_faulted = true;
        }
        if (seh_faulted)
        {
            true_flight_hot_path_exception_fail_closed();
        }
        g_active_hook_callbacks.fetch_sub(1, std::memory_order_acq_rel);
    }

    auto true_flight_ensure_timer(TrueFlightRuntime& state, std::string& failure) -> bool
    {
        if (state.maintenance_timer)
        {
            return true;
        }
        state.maintenance_timer = SetTimer(nullptr,
                                           0,
                                           TrueFlightMaintenanceIntervalMs,
                                           true_flight_maintenance_timer_proc);
        if (!state.maintenance_timer)
        {
            failure = "true_flight_timer_install_failed win32=" + std::to_string(GetLastError());
            return false;
        }
        return true;
    }

    auto maintain_true_flight_on_game_thread() -> void
    {
        auto& state = g_true_flight;
        const auto expected_thread = g_game_thread_id.load(std::memory_order_acquire);
        if (!expected_thread || GetCurrentThreadId() != expected_thread)
        {
            return;
        }
        if (!state.enabled && !state.restoring)
        {
            true_flight_finish_restore(state);
            return;
        }
        if (state.enabled)
        {
            const auto now = GetTickCount64();
            if (!g_running.load(std::memory_order_acquire))
            {
                true_flight_begin_restore(state, "bridge_lost");
            }
            else if (!runtime_contract::true_flight_heartbeat_lease_current(
                         state.heartbeat_tick_ms,
                         now,
                         TrueFlightHeartbeatLeaseMs))
            {
                true_flight_begin_restore(state, "heartbeat_stale");
            }
            else
            {
                TrueFlightResolvedObjects current{};
                std::string failure{};
                if (!true_flight_resolve_objects(state, current, failure))
                {
                    if (state.pawn || !true_flight_failure_is_waiting_for_pawn(failure))
                    {
                        true_flight_begin_restore(state, "pawn_or_world_unavailable:" + failure);
                    }
                    else
                    {
                        state.waiting_for_pawn = true;
                    }
                }
                else if (state.pawn && (current.pawn != state.pawn || current.world != state.world))
                {
                    true_flight_begin_restore(state, "pawn_or_world_replaced");
                }
                else if (!state.pawn)
                {
                    if (!true_flight_bind_pawn(state, current, failure))
                    {
                        state.last_error = failure;
                        true_flight_begin_restore(state, "pawn_bind_failed:" + failure);
                    }
                    else
                    {
                        state.waiting_for_pawn = false;
                    }
                }
                else if (!true_flight_network_backend_still_current(state))
                {
                    true_flight_begin_restore(state,
                                              "network_backend_replaced_or_unavailable");
                }
            }
        }
        if (state.pawn && live_uobject_not_destroyed(state.pawn))
        {
            true_flight_sample_telemetry(state);
        }
        if (state.restoring)
        {
            if (!live_uobject_not_destroyed(state.pawn))
            {
                state.last_error = "restore_target_destroyed";
                state.restore_unconfirmed = true;
                true_flight_publish_restore_truth(state);
                true_flight_finish_restore(state);
                return;
            }
            const auto restore_elapsed = state.restore_started_tick_ms &&
                                                 GetTickCount64() >= state.restore_started_tick_ms
                                             ? GetTickCount64() - state.restore_started_tick_ms
                                             : 0;
            const bool predicted_mode_accepted = runtime_contract::true_flight_restore_mode_accepted(
                state.observed_name_valid,
                state.observed_name.comparison_index,
                state.observed_name.number,
                state.original_name_valid,
                state.original_name.comparison_index,
                state.original_name.number);
            if (state.patched_restore_frames >= TrueFlightMinimumRestoreInputFrames &&
                restore_elapsed >= 500 && predicted_mode_accepted)
            {
                state.restore_confirmed = true;
                state.restore_unconfirmed = false;
                true_flight_publish_restore_truth(state);
                true_flight_finish_restore(state);
            }
        }
    }

    auto true_flight_enable_on_game_thread(TrueFlightRuntime& state,
                                           const std::shared_ptr<QueuedTrueFlightJob>& job) -> std::string
    {
        {
            // This is only an admission snapshot.  Reflection and UE calls must
            // not hold the lifecycle mutex: shutdown uses the same mutex as a
            // short final-commit barrier and must remain able to cancel stalled
            // setup work.
            std::lock_guard<std::mutex> lifecycle_lock(g_true_flight_lifecycle_mutex);
            if (!runtime_contract::true_flight_enable_commit_allowed(
                    g_true_flight_public_admission.load(std::memory_order_acquire),
                    job->cancelled.load(std::memory_order_acquire)))
            {
                return true_flight_response(state,
                                            false,
                                            "bridge_stopping",
                                            "bridge shutdown rejected true flight enablement");
            }
        }

        // A repeated enable is also a lease renewal.  Evaluate the prior lease
        // before looking at state.enabled so a command arriving after expiry
        // cannot resurrect stale flight by overwriting heartbeat_tick_ms first.
        maintain_true_flight_on_game_thread();
        if (state.enabled)
        {
            bool admission_open = false;
            bool request_cancelled = false;
            bool committed = false;
            {
                std::lock_guard<std::mutex> lifecycle_lock(g_true_flight_lifecycle_mutex);
                admission_open = g_true_flight_public_admission.load(std::memory_order_acquire);
                request_cancelled = job->cancelled.load(std::memory_order_acquire);
                if (runtime_contract::true_flight_enable_commit_allowed(admission_open,
                                                                        request_cancelled))
                {
                    committed = runtime_contract::true_flight_job_try_commit(job->terminal_state);
                    if (committed)
                    {
                        state.heartbeat_tick_ms = GetTickCount64();
                    }
                }
            }
            if (!committed)
            {
                return true_flight_response(state,
                                            false,
                                            admission_open ? "true_flight_cancelled" : "bridge_stopping",
                                            admission_open
                                                ? "true flight request was cancelled before enablement committed"
                                                : "bridge shutdown rejected true flight enablement");
            }
            true_flight_sample_telemetry(state);
            return true_flight_response(state, true, "true_flight_enabled", "true flight is already enabled");
        }
        if (state.restoring)
        {
            return true_flight_response(state,
                                        false,
                                        "true_flight_restoring",
                                        "true flight cannot be enabled until movement mode restoration completes");
        }
        std::string failure{};
        if (!true_flight_prepare_reflection(state, failure) || job->cancelled.load(std::memory_order_acquire))
        {
            return true_flight_response(state,
                                        false,
                                        "true_flight_setup_failed",
                                        job->cancelled.load() ? "true flight request was cancelled" : failure);
        }
        TrueFlightResolvedObjects objects{};
        const bool resolved = true_flight_resolve_objects(state, objects, failure);
        if (!resolved)
        {
            state.last_error = failure;
            state.waiting_for_pawn = true_flight_failure_is_waiting_for_pawn(failure);
            return true_flight_response(state,
                                        false,
                                        state.waiting_for_pawn
                                            ? "true_flight_pawn_unavailable"
                                            : "true_flight_pawn_schema_failed",
                                        failure);
        }
        if (!runtime_contract::true_flight_enable_commit_allowed(
                g_true_flight_public_admission.load(std::memory_order_acquire),
                job->cancelled.load(std::memory_order_acquire)))
        {
            return true_flight_response(state,
                                        false,
                                        g_true_flight_public_admission.load(std::memory_order_acquire)
                                            ? "true_flight_cancelled"
                                            : "bridge_stopping",
                                        g_true_flight_public_admission.load(std::memory_order_acquire)
                                            ? "true flight request was cancelled"
                                            : "bridge shutdown rejected true flight enablement");
        }
        state.last_error.clear();
        state.last_restore_reason.clear();
        state.waiting_for_pawn = false;
        if (!true_flight_bind_pawn(state, objects, failure))
        {
            state.last_error = failure;
            return true_flight_response(state, false, "true_flight_schema_failed", failure);
        }
        if (!runtime_contract::true_flight_enable_commit_allowed(
                g_true_flight_public_admission.load(std::memory_order_acquire),
                job->cancelled.load(std::memory_order_acquire)))
        {
            return true_flight_response(state,
                                        false,
                                        g_true_flight_public_admission.load(std::memory_order_acquire)
                                            ? "true_flight_cancelled"
                                            : "bridge_stopping",
                                        job->cancelled.load(std::memory_order_acquire)
                                            ? "true flight request was cancelled"
                                            : "bridge shutdown rejected true flight enablement");
        }
        if (!true_flight_ensure_timer(state, failure))
        {
            state.last_error = failure;
            return true_flight_response(state, false, "true_flight_timer_failed", failure);
        }
        bool admission_open = false;
        bool request_cancelled = false;
        bool committed = false;
        {
            // Shutdown closes admission and then takes this mutex.  Publishing
            // enabled state inside the same short section makes the winner of
            // the close/commit race unambiguous without pinning shutdown behind
            // reflection scans or ProcessEvent calls.
            std::lock_guard<std::mutex> lifecycle_lock(g_true_flight_lifecycle_mutex);
            admission_open = g_true_flight_public_admission.load(std::memory_order_acquire);
            request_cancelled = job->cancelled.load(std::memory_order_acquire);
            if (runtime_contract::true_flight_enable_commit_allowed(admission_open,
                                                                    request_cancelled))
            {
                committed = runtime_contract::true_flight_job_try_commit(job->terminal_state);
                if (committed)
                {
                    state.heartbeat_tick_ms = GetTickCount64();
                    state.enabled = true;
                    state.restoring = false;
                    state.restore_confirmed = false;
                    state.restore_unconfirmed = false;
                    true_flight_publish_restore_truth(state);
                    g_true_flight_enabled.store(true, std::memory_order_release);
                    g_true_flight_restoring.store(false, std::memory_order_release);
                    g_true_flight_runtime_required.store(true, std::memory_order_release);
                }
            }
        }
        if (!committed)
        {
            if (state.maintenance_timer)
            {
                KillTimer(nullptr, state.maintenance_timer);
                state.maintenance_timer = 0;
            }
            return true_flight_response(state,
                                        false,
                                        admission_open ? "true_flight_cancelled" : "bridge_stopping",
                                        admission_open
                                            ? "true flight request was cancelled before enablement committed"
                                            : "bridge shutdown rejected true flight enablement");
        }
        return true_flight_response(state,
                                    true,
                                    "true_flight_enabled",
                                    "true flight enabled through Mover input");
    }

    auto true_flight_process_job_on_game_thread(const std::shared_ptr<QueuedTrueFlightJob>& job) -> std::string
    {
        auto& state = g_true_flight;
        if (!job || job->cancelled.load(std::memory_order_acquire) ||
            !runtime_contract::true_flight_job_try_start(job->terminal_state))
        {
            return true_flight_response(state, false, "true_flight_cancelled", "true flight request was cancelled");
        }
        switch (job->type)
        {
        case TrueFlightJobType::Set:
            if (job->requested_enabled)
            {
                return true_flight_enable_on_game_thread(state, job);
            }
            if (!runtime_contract::true_flight_job_try_commit(job->terminal_state))
            {
                return true_flight_response(state,
                                            false,
                                            "true_flight_cancelled",
                                            "true flight disable request was cancelled before commit");
            }
            if (state.enabled || state.restoring)
            {
                true_flight_begin_restore(state, "user_disabled");
            }
            return true_flight_response(state,
                                        true,
                                        state.restoring ? "true_flight_restore_queued" : "true_flight_disabled",
                                        state.restoring ? "true flight disabled; restoring the original Mover mode"
                                                        : "true flight is disabled");
        case TrueFlightJobType::Heartbeat:
        {
            // Expiry is evaluated against the old timestamp.  Only a heartbeat
            // that wins the final admission/cancellation commit may renew it.
            maintain_true_flight_on_game_thread();
            bool admission_open = false;
            bool committed = false;
            {
                std::lock_guard<std::mutex> lifecycle_lock(g_true_flight_lifecycle_mutex);
                admission_open = g_true_flight_public_admission.load(std::memory_order_acquire);
                if (runtime_contract::true_flight_enable_commit_allowed(
                        admission_open,
                        job->cancelled.load(std::memory_order_acquire)))
                {
                    committed = runtime_contract::true_flight_job_try_commit(job->terminal_state);
                    if (committed && state.enabled)
                    {
                        state.heartbeat_tick_ms = GetTickCount64();
                    }
                }
            }
            if (!committed)
            {
                return true_flight_response(state,
                                            false,
                                            admission_open ? "true_flight_cancelled" : "bridge_stopping",
                                            admission_open
                                                ? "true flight heartbeat was cancelled before commit"
                                                : "bridge shutdown rejected the true flight heartbeat");
            }
            return true_flight_response(state, true, "true_flight_heartbeat", "true flight heartbeat accepted");
        }
        case TrueFlightJobType::ShutdownRestore:
            if (!runtime_contract::true_flight_job_try_commit(job->terminal_state))
            {
                return true_flight_response(state,
                                            false,
                                            "true_flight_cancelled",
                                            "true flight shutdown restore was cancelled before commit");
            }
            if (state.enabled || state.restoring)
            {
                true_flight_begin_restore(state, "bridge_shutdown");
            }
            return true_flight_response(state,
                                        true,
                                        state.restoring ? "true_flight_shutdown_restoring" : "true_flight_shutdown_restored",
                                        state.restoring ? "bridge shutdown is restoring the original Mover mode"
                                                        : "true flight is inactive");
        case TrueFlightJobType::ForceInactive:
            if (!runtime_contract::true_flight_job_try_commit(job->terminal_state))
            {
                return true_flight_response(state,
                                            false,
                                            "true_flight_cancelled",
                                            "true flight force-inactive request was cancelled before commit");
            }
            state.restore_confirmed = false;
            state.restore_unconfirmed = true;
            true_flight_publish_restore_truth(state);
            state.enabled = false;
            state.restoring = false;
            state.waiting_for_pawn = false;
            g_true_flight_enabled.store(false, std::memory_order_release);
            g_true_flight_restoring.store(false, std::memory_order_release);
            g_true_flight_runtime_required.store(false, std::memory_order_release);
            if (state.maintenance_timer)
            {
                KillTimer(nullptr, state.maintenance_timer);
                state.maintenance_timer = 0;
            }
            return true_flight_response(state,
                                        true,
                                        "true_flight_forced_inactive",
                                        "true flight runtime is inactive");
        case TrueFlightJobType::Status:
        default:
            maintain_true_flight_on_game_thread();
            if (!state.enabled && !state.restoring)
            {
                (void)true_flight_refresh_read_only_observer(state, &job->cancelled);
            }
            else
            {
                true_flight_sample_observed_pawns(state, &job->cancelled);
            }
            if (job->cancelled.load(std::memory_order_acquire))
            {
                return true_flight_response(state,
                                            false,
                                            "true_flight_cancelled",
                                            "true flight status request was cancelled");
            }
            if (!runtime_contract::true_flight_job_try_commit(job->terminal_state))
            {
                return true_flight_response(state,
                                            false,
                                            "true_flight_cancelled",
                                            "true flight status request was cancelled before commit");
            }
            return true_flight_response(state, true, "true_flight_status", "true flight status");
        }
    }

    // This helper deliberately owns no C++ lease. An SEH leaving the indirect
    // operation runs the termination handler before the outer game-thread
    // recovery boundary executes, so recovery can always reacquire the jobs
    // mutex instead of deadlocking on a skipped lock_guard destructor.
    auto true_flight_run_jobs_locked_seh_safe(TrueFlightJobsLockedOperation operation,
                                               void* context) -> void
    {
        if (!operation)
        {
            return;
        }
        bool locked = false;
        __try
        {
            g_true_flight_jobs_mutex.lock();
            locked = true;
            operation(context);
        }
        __finally
        {
            if (locked)
            {
                g_true_flight_jobs_mutex.unlock();
            }
        }
    }

    auto true_flight_try_run_jobs_locked_seh_safe(TrueFlightJobsLockedOperation operation,
                                                   void* context) -> bool
    {
        bool completed = false;
        __try
        {
            true_flight_run_jobs_locked_seh_safe(operation, context);
            completed = true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            completed = false;
        }
        return completed;
    }

    struct TrueFlightRegisterJobsContext
    {
        std::vector<std::shared_ptr<QueuedTrueFlightJob>>* jobs{nullptr};
        bool registered{false};
    };

    auto true_flight_register_jobs_locked(void* raw_context) -> void
    {
        auto& context = *static_cast<TrueFlightRegisterJobsContext*>(raw_context);
        if (!context.jobs)
        {
            return;
        }
        // Publish every queued job in the global executing registry before it
        // leaves the global queued registry. If an SEH lands between these
        // operations, recovery may see a duplicate but can never lose the job.
        g_executing_true_flight_jobs.insert(g_executing_true_flight_jobs.end(),
                                            g_true_flight_jobs.begin(),
                                            g_true_flight_jobs.end());
        context.jobs->swap(g_true_flight_jobs);
        context.registered = true;
    }

    auto true_flight_terminalise_registration_failure(
        const std::shared_ptr<QueuedTrueFlightJob>& job) -> void
    {
        if (!job)
        {
            return;
        }
        if (runtime_contract::true_flight_job_try_cancel(job->terminal_state))
        {
            job->cancelled.store(true, std::memory_order_release);
        }
        try
        {
            job->response = response_json(
                false,
                "true_flight_dispatch_allocation_failed",
                0,
                1,
                "true flight dispatch could not register executing work",
                "\"enabled\":" + std::string(json_bool(
                    g_true_flight_enabled.load(std::memory_order_acquire))));
        }
        catch (...)
        {
            job->response.clear();
        }
        job->done = true;
    }

    struct TrueFlightRegistrationFailureContext
    {
        std::vector<std::shared_ptr<QueuedTrueFlightJob>>* local_jobs{nullptr};
    };

    auto true_flight_finish_registration_failure_locked(void* raw_context) -> void
    {
        auto& context = *static_cast<TrueFlightRegistrationFailureContext*>(raw_context);
        const auto terminalise_and_remove = [&](const std::shared_ptr<QueuedTrueFlightJob>& job) {
            true_flight_terminalise_registration_failure(job);
            g_executing_true_flight_jobs.erase(
                std::remove(g_executing_true_flight_jobs.begin(),
                            g_executing_true_flight_jobs.end(),
                            job),
                g_executing_true_flight_jobs.end());
        };
        for (const auto& job : g_true_flight_jobs)
        {
            terminalise_and_remove(job);
        }
        if (context.local_jobs)
        {
            for (const auto& job : *context.local_jobs)
            {
                terminalise_and_remove(job);
            }
        }
        g_true_flight_jobs.clear();
    }

    struct TrueFlightJobCleanupContext
    {
        const std::shared_ptr<QueuedTrueFlightJob>* job{nullptr};
    };

    auto true_flight_cleanup_job_locked(void* raw_context) -> void
    {
        auto& context = *static_cast<TrueFlightJobCleanupContext*>(raw_context);
        if (!context.job || !*context.job)
        {
            return;
        }
        const auto& job = *context.job;
        job->response.clear();
        job->done = true;
        g_executing_true_flight_jobs.erase(
            std::remove(g_executing_true_flight_jobs.begin(),
                        g_executing_true_flight_jobs.end(),
                        job),
            g_executing_true_flight_jobs.end());
    }

    struct TrueFlightJobCompletionContext
    {
        const std::shared_ptr<QueuedTrueFlightJob>* job{nullptr};
        std::string* response{nullptr};
        bool* completed{nullptr};
    };

    auto true_flight_complete_job_locked(void* raw_context) -> void
    {
        auto& context = *static_cast<TrueFlightJobCompletionContext*>(raw_context);
        if (!context.job || !*context.job || !context.response || !context.completed)
        {
            return;
        }
        const auto& job = *context.job;
        job->response = std::move(*context.response);
        job->done = true;
        g_executing_true_flight_jobs.erase(
            std::remove(g_executing_true_flight_jobs.begin(),
                        g_executing_true_flight_jobs.end(),
                        job),
            g_executing_true_flight_jobs.end());
        *context.completed = true;
    }

    auto drain_true_flight_jobs_on_game_thread() -> void
    {
        const auto expected_thread = g_game_thread_id.load(std::memory_order_acquire);
        if (!expected_thread || GetCurrentThreadId() != expected_thread)
        {
            return;
        }
        struct TrueFlightDispatchLease
        {
            ~TrueFlightDispatchLease()
            {
                g_true_flight_dispatch_active.store(false, std::memory_order_release);
            }
        } dispatch_lease{};
        // The destructor clears this for every normal return and C++ unwind. An
        // SEH caught by the outer /EHsc boundary deliberately leaves it set so
        // fail_true_flight_dispatch_after_exception can repair global leases.
        g_true_flight_dispatch_active.store(true, std::memory_order_release);
        std::vector<std::shared_ptr<QueuedTrueFlightJob>> jobs{};
        TrueFlightRegisterJobsContext registration{&jobs, false};
        try
        {
            true_flight_run_jobs_locked_seh_safe(true_flight_register_jobs_locked,
                                                 &registration);
        }
        catch (...)
        {
            TrueFlightRegistrationFailureContext failure_context{&jobs};
            try
            {
                true_flight_run_jobs_locked_seh_safe(
                    true_flight_finish_registration_failure_locked,
                    &failure_context);
            }
            catch (...)
            {
            }
        }
        if (!registration.registered)
        {
            g_true_flight_jobs_cv.notify_all();
            return;
        }
        for (const auto& job : jobs)
        {
            g_true_flight_executing_jobs.fetch_add(1, std::memory_order_acq_rel);
            struct ExecutingLease
            {
                const std::shared_ptr<QueuedTrueFlightJob>& job;
                bool completed{false};

                ~ExecutingLease() noexcept
                {
                    if (!completed)
                    {
                        try
                        {
                            TrueFlightJobCleanupContext cleanup_context{&job};
                            true_flight_run_jobs_locked_seh_safe(
                                true_flight_cleanup_job_locked,
                                &cleanup_context);
                        }
                        catch (...)
                        {
                            // Preserve terminal progress even under a native
                            // allocation/locking failure; an empty response is
                            // treated as a transport failure by the caller.
                            job->done = true;
                        }
                    }
                    g_true_flight_executing_jobs.fetch_sub(1, std::memory_order_acq_rel);
                    g_true_flight_jobs_cv.notify_all();
                }
            } executing_lease{job};
            std::string response{};
            try
            {
                response = true_flight_process_job_on_game_thread(job);
            }
            catch (...)
            {
                try
                {
                    response = response_json(false,
                                             "true_flight_dispatch_exception",
                                             0,
                                             1,
                                             "true flight dispatch stopped after a native exception",
                                             "\"enabled\":" + std::string(json_bool(
                                                 g_true_flight_enabled.load(std::memory_order_acquire))));
                }
                catch (...)
                {
                    response.clear();
                }
            }
            TrueFlightJobCompletionContext completion_context{
                &job,
                &response,
                &executing_lease.completed};
            true_flight_run_jobs_locked_seh_safe(true_flight_complete_job_locked,
                                                 &completion_context);
        }
    }

    auto true_flight_atomic_metadata() -> std::string
    {
        const auto now = GetTickCount64();
        const bool enabled = g_true_flight_enabled.load(std::memory_order_acquire);
        const bool restoring = g_true_flight_restoring.load(std::memory_order_acquire);
        const bool evidence_visible =
            runtime_contract::true_flight_network_evidence_visible(enabled, restoring) &&
            g_true_flight_network_session_detected.load(std::memory_order_acquire);
        const bool transport_observed = evidence_visible &&
            g_true_flight_network_transport_observed.load(std::memory_order_acquire);
        const bool input_correction_observed = evidence_visible &&
            g_true_flight_server_input_correction_observed.load(
                std::memory_order_acquire);
        const bool reply_observed = evidence_visible &&
            g_true_flight_server_reply_observed.load(std::memory_order_acquire);
        const bool backend_ready =
            g_true_flight_network_backend_ready.load(std::memory_order_acquire);
        const bool payload_schema_valid =
            g_true_flight_network_payload_schema_valid.load(std::memory_order_acquire);
        const bool exact_flying_input_submitted = evidence_visible &&
            g_true_flight_exact_flying_input_submitted.load(
                std::memory_order_acquire);
        const int outbound_flying_server_frame = evidence_visible
                                                     ? g_true_flight_outbound_flying_server_frame.load(
                                                           std::memory_order_acquire)
                                                     : -1;
        const int authoritative_flying_server_frame = evidence_visible
                                                          ? g_true_flight_authoritative_flying_server_frame.load(
                                                                std::memory_order_acquire)
                                                          : -1;
        const auto authoritative_confirmation_tick = evidence_visible
                                                          ? g_true_flight_authoritative_confirmation_tick_ms.load(
                                                                std::memory_order_acquire)
                                                          : 0;
        const auto authoritative_confirmation_age =
            authoritative_confirmation_tick && now >= authoritative_confirmation_tick
                ? now - authoritative_confirmation_tick
                : 0;
        const bool authoritative_confirmation_fresh = evidence_visible &&
            runtime_contract::true_flight_heartbeat_lease_current(
                authoritative_confirmation_tick,
                now,
                TrueFlightRemoteConfirmationLeaseMs);
        const bool remote_confirmed = evidence_visible && transport_observed &&
            reply_observed && backend_ready && payload_schema_valid &&
            exact_flying_input_submitted && outbound_flying_server_frame >= 0 &&
            authoritative_flying_server_frame > outbound_flying_server_frame &&
            authoritative_confirmation_fresh &&
            g_true_flight_remote_server_mode_confirmed.load(
                std::memory_order_acquire);
        const char* acceptance = remote_confirmed
                                     ? "remote_server_mode_confirmed"
                                     : (reply_observed
                                            ? "remote_reply_observed_unconfirmed"
                                            : "not_observed");
        return "\"enabled\":" + std::string(json_bool(enabled)) +
               ",\"restoring\":" +
               std::string(json_bool(restoring)) +
               ",\"restore_confirmed\":" +
               std::string(json_bool(g_true_flight_restore_confirmed.load(std::memory_order_acquire))) +
               ",\"restore_unconfirmed\":" +
               std::string(json_bool(g_true_flight_restore_unconfirmed.load(std::memory_order_acquire))) +
               ",\"replication_route\":\"mover_suggested_movement_mode_input\"" +
               ",\"online_verified\":" + std::string(json_bool(remote_confirmed)) +
               ",\"authority_confirmation\":\"" + std::string(acceptance) + "\"" +
               ",\"network_backend_ready\":" +
               std::string(json_bool(backend_ready)) +
               ",\"network_backend_schema_valid\":" +
               std::string(json_bool(g_true_flight_network_backend_schema_valid.load(
                   std::memory_order_acquire))) +
               ",\"network_payload_schema_valid\":" +
               std::string(json_bool(payload_schema_valid)) +
               ",\"network_session_schema_valid\":" +
               std::string(json_bool(g_true_flight_network_session_schema_valid.load(
                   std::memory_order_acquire))) +
               ",\"network_session_detected\":" +
               std::string(json_bool(g_true_flight_network_session_detected.load(
                   std::memory_order_acquire))) +
               ",\"network_transport_observed\":" +
               std::string(json_bool(transport_observed)) +
               ",\"server_input_correction_observed\":" +
               std::string(json_bool(input_correction_observed)) +
               ",\"server_reply_observed\":" +
               std::string(json_bool(reply_observed)) +
               ",\"server_accepted\":" + std::string(json_bool(remote_confirmed)) +
               ",\"server_acceptance\":\"" + std::string(acceptance) + "\"" +
               ",\"exact_flying_input_submitted\":" +
               std::string(json_bool(exact_flying_input_submitted)) +
               ",\"outbound_flying_server_frame\":" +
               std::to_string(outbound_flying_server_frame) +
               ",\"authoritative_flying_server_frame\":" +
               std::to_string(authoritative_flying_server_frame) +
               ",\"authoritative_confirmation_fresh\":" +
               std::string(json_bool(authoritative_confirmation_fresh)) +
               ",\"authoritative_confirmation_age_ms\":" +
               std::to_string(authoritative_confirmation_age) +
               ",\"authoritative_confirmation_lease_ms\":" +
               std::to_string(TrueFlightRemoteConfirmationLeaseMs) +
               ",\"server_receive_input_calls\":" +
               std::to_string(g_true_flight_server_receive_input_calls.load(
                   std::memory_order_acquire)) +
               ",\"on_rep_inputs_calls\":" +
               std::to_string(g_true_flight_on_rep_inputs_calls.load(
                   std::memory_order_acquire)) +
               ",\"on_rep_states_calls\":" +
               std::to_string(g_true_flight_on_rep_states_calls.load(
                   std::memory_order_acquire));
    }

    auto true_flight_terminalise_job_after_dispatch_exception(
        const std::shared_ptr<QueuedTrueFlightJob>& job) -> void
    {
        if (!job)
        {
            return;
        }
        if (runtime_contract::true_flight_job_try_cancel(job->terminal_state))
        {
            job->cancelled.store(true, std::memory_order_release);
        }
        const bool committed = job->terminal_state.load(std::memory_order_acquire) ==
                               runtime_contract::TrueFlightJobTerminalState::Committed;
        try
        {
            job->response = response_json(
                false,
                "true_flight_dispatch_exception",
                0,
                1,
                "true flight dispatch stopped after a structured exception",
                true_flight_atomic_metadata() +
                    ",\"command_committed\":" + std::string(json_bool(committed)));
        }
        catch (...)
        {
            job->response.clear();
        }
        job->done = true;
    }

    auto true_flight_repair_jobs_after_dispatch_exception_locked(void*) -> void
    {
        for (const auto& job : g_true_flight_jobs)
        {
            true_flight_terminalise_job_after_dispatch_exception(job);
        }
        for (const auto& job : g_executing_true_flight_jobs)
        {
            true_flight_terminalise_job_after_dispatch_exception(job);
        }
        g_true_flight_jobs.clear();
        g_executing_true_flight_jobs.clear();
        g_true_flight_executing_jobs.store(0, std::memory_order_release);
    }

    auto fail_true_flight_dispatch_after_exception() noexcept -> void
    {
        if (!g_true_flight_dispatch_active.exchange(false, std::memory_order_acq_rel))
        {
            return;
        }

        auto& state = g_true_flight;
        const bool restoration_truth_at_risk = state.enabled || state.restoring ||
                                               g_true_flight_runtime_required.load(
                                                   std::memory_order_acquire);
        state.enabled = false;
        state.restoring = false;
        state.waiting_for_pawn = false;
        if (restoration_truth_at_risk)
        {
            state.restore_confirmed = false;
            state.restore_unconfirmed = true;
            true_flight_publish_restore_truth(state);
        }
        g_true_flight_enabled.store(false, std::memory_order_release);
        g_true_flight_restoring.store(false, std::memory_order_release);
        g_true_flight_runtime_required.store(false, std::memory_order_release);
        if (state.maintenance_timer)
        {
            KillTimer(nullptr, state.maintenance_timer);
            state.maintenance_timer = 0;
        }
        try
        {
            state.last_error = "true_flight_dispatch_structured_exception";
        }
        catch (...)
        {
        }

        try
        {
            if (!true_flight_try_run_jobs_locked_seh_safe(
                    true_flight_repair_jobs_after_dispatch_exception_locked,
                    nullptr))
            {
                g_true_flight_executing_jobs.store(0, std::memory_order_release);
            }
        }
        catch (...)
        {
            // Preserve counter progress even if the native runtime cannot build
            // an error response. The guaranteed-unlock helper has already
            // released the jobs mutex before control reaches this fallback.
            g_true_flight_executing_jobs.store(0, std::memory_order_release);
        }
        g_true_flight_jobs_cv.notify_all();
    }

    auto true_flight_job_is_public(const std::shared_ptr<QueuedTrueFlightJob>& job) -> bool
    {
        return job && (job->type == TrueFlightJobType::Set ||
                       job->type == TrueFlightJobType::Status ||
                       job->type == TrueFlightJobType::Heartbeat);
    }

    auto true_flight_close_public_admission_and_cancel() -> void
    {
        // Any submitter that passed admission and any enable setup already in
        // progress must cross the same final-commit barrier before teardown is
        // allowed to proceed. The close store itself is linearized by that
        // barrier, so no commit can observe open admission and land afterward.
        auto lifecycle_lock = runtime_contract::true_flight_close_public_admission_linearized(
            g_true_flight_lifecycle_mutex,
            g_true_flight_public_admission);
        {
            std::lock_guard<std::mutex> jobs_lock(g_true_flight_jobs_mutex);
            for (const auto& job : g_true_flight_jobs)
            {
                if (true_flight_job_is_public(job) &&
                    runtime_contract::true_flight_job_try_cancel(job->terminal_state))
                {
                    job->cancelled.store(true, std::memory_order_release);
                }
            }
            for (const auto& job : g_executing_true_flight_jobs)
            {
                if (true_flight_job_is_public(job) &&
                    runtime_contract::true_flight_job_try_cancel(job->terminal_state))
                {
                    job->cancelled.store(true, std::memory_order_release);
                }
            }
        }
        lifecycle_lock.unlock();
        post_paint_dispatch_message();
        g_true_flight_jobs_cv.notify_all();
    }

    auto true_flight_wait_for_public_jobs_quiescent(std::chrono::milliseconds timeout) -> bool
    {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        for (;;)
        {
            bool public_jobs_active = false;
            {
                std::lock_guard<std::mutex> lock(g_true_flight_jobs_mutex);
                public_jobs_active = std::any_of(g_true_flight_jobs.begin(),
                                                 g_true_flight_jobs.end(),
                                                 true_flight_job_is_public) ||
                                     std::any_of(g_executing_true_flight_jobs.begin(),
                                                 g_executing_true_flight_jobs.end(),
                                                 true_flight_job_is_public);
            }
            if (!public_jobs_active &&
                g_true_flight_pending_jobs.load(std::memory_order_acquire) == 0 &&
                g_true_flight_executing_jobs.load(std::memory_order_acquire) == 0)
            {
                return true;
            }
            if (std::chrono::steady_clock::now() >= deadline)
            {
                return false;
            }
            post_paint_dispatch_message();
            Sleep(5);
        }
    }

    auto true_flight_submit_job(TrueFlightJobType type,
                                bool requested_enabled,
                                std::chrono::milliseconds timeout) -> std::string
    {
        g_true_flight_pending_jobs.fetch_add(1, std::memory_order_acq_rel);
        struct PendingLease
        {
            ~PendingLease()
            {
                g_true_flight_pending_jobs.fetch_sub(1, std::memory_order_acq_rel);
                uninstall_message_hook_if_idle();
            }
        } pending_lease{};

        const bool public_job = type == TrueFlightJobType::Set ||
                                type == TrueFlightJobType::Status ||
                                type == TrueFlightJobType::Heartbeat;
        std::unique_lock<std::mutex> lifecycle_lock(g_true_flight_lifecycle_mutex);
        if (public_job && !g_true_flight_public_admission.load(std::memory_order_acquire))
        {
            return response_json(false,
                                 "bridge_stopping",
                                 0,
                                 1,
                                 "bridge shutdown rejected the true flight command",
                                 true_flight_atomic_metadata());
        }
        std::string failure{};
        if (!install_process_event_hook(failure))
        {
            return response_json(false,
                                 "true_flight_dispatch_install_failed",
                                 0,
                                 1,
                                 failure,
                                 true_flight_atomic_metadata());
        }
        std::shared_ptr<QueuedTrueFlightJob> job{};
        try
        {
            job = std::make_shared<QueuedTrueFlightJob>();
            job->type = type;
            job->requested_enabled = requested_enabled;
            std::lock_guard<std::mutex> lock(g_true_flight_jobs_mutex);
            g_true_flight_jobs.push_back(job);
        }
        catch (...)
        {
            return response_json(false,
                                 "true_flight_queue_allocation_failed",
                                 0,
                                 1,
                                 "true flight command could not be queued",
                                 true_flight_atomic_metadata());
        }
        lifecycle_lock.unlock();
        post_paint_dispatch_message();
        std::unique_lock<std::mutex> lock(g_true_flight_jobs_mutex);
        if (!g_true_flight_jobs_cv.wait_for(lock, timeout, [&]() { return job->done; }))
        {
            if (runtime_contract::true_flight_job_try_cancel(job->terminal_state))
            {
                job->cancelled.store(true, std::memory_order_release);
                g_true_flight_jobs.erase(std::remove(g_true_flight_jobs.begin(),
                                                     g_true_flight_jobs.end(),
                                                     job),
                                         g_true_flight_jobs.end());
                lock.unlock();
                return response_json(false,
                                     "true_flight_dispatch_timeout",
                                     0,
                                     1,
                                     "game thread did not complete the true flight command",
                                     true_flight_atomic_metadata());
            }
            if (job->terminal_state.load(std::memory_order_acquire) ==
                runtime_contract::TrueFlightJobTerminalState::Committed)
            {
                // The game thread won the final side-effect commit. It is now
                // too late to report a timeout as though the command had not
                // happened. Give response publication a small bounded grace,
                // but never let a lost dispatch lease pin this TCP handler and
                // bridge teardown forever.
                if (g_true_flight_jobs_cv.wait_for(
                        lock,
                        std::chrono::milliseconds(TrueFlightCommittedCompletionGraceMs),
                        [&]() { return job->done; }))
                {
                    return job->response;
                }
                lock.unlock();
                return response_json(false,
                                     "true_flight_committed_completion_timeout",
                                     0,
                                     1,
                                     "true flight command committed but response completion was not observed",
                                     true_flight_atomic_metadata() +
                                         ",\"command_committed\":true");
            }
            g_true_flight_jobs.erase(std::remove(g_true_flight_jobs.begin(),
                                                 g_true_flight_jobs.end(),
                                                 job),
                                     g_true_flight_jobs.end());
            lock.unlock();
            return response_json(false,
                                 "true_flight_dispatch_timeout",
                                 0,
                                 1,
                                 "game thread did not complete the true flight command",
                                 true_flight_atomic_metadata());
        }
        return job->response;
    }

    auto handle_true_flight_request(const std::string& request_type,
                                    const std::string& request) -> std::string
    {
        if (request_type == "true_flight_set")
        {
            bool enabled = false;
            if (!runtime_contract::parse_canonical_true_flight_request(request,
                                                                        request_type,
                                                                        true,
                                                                        enabled))
            {
                return response_json(false,
                                     "true_flight_request_invalid",
                                     0,
                                     1,
                                     "true_flight_set requires exactly type and a strict boolean enabled field",
                                     true_flight_atomic_metadata());
            }
            if (enabled && !g_true_flight_public_admission.load(std::memory_order_acquire))
            {
                return response_json(false,
                                     "bridge_stopping",
                                     0,
                                     1,
                                     "bridge shutdown rejected true flight enablement",
                                     true_flight_atomic_metadata());
            }
            return true_flight_submit_job(TrueFlightJobType::Set,
                                          enabled,
                                          std::chrono::milliseconds(2500));
        }
        if (request_type == "true_flight_heartbeat")
        {
            bool ignored = false;
            if (!runtime_contract::parse_canonical_true_flight_request(request,
                                                                        request_type,
                                                                        false,
                                                                        ignored))
            {
                return response_json(false,
                                     "true_flight_request_invalid",
                                     0,
                                     1,
                                     "true_flight_heartbeat requires the canonical type-only object",
                                     true_flight_atomic_metadata());
            }
            return true_flight_submit_job(TrueFlightJobType::Heartbeat,
                                          false,
                                          std::chrono::milliseconds(500));
        }
        bool ignored = false;
        if (!runtime_contract::parse_canonical_true_flight_request(request,
                                                                    "true_flight_status",
                                                                    false,
                                                                    ignored))
        {
            return response_json(false,
                                 "true_flight_request_invalid",
                                 0,
                                 1,
                                 "true_flight_status requires the canonical type-only object",
                                 true_flight_atomic_metadata());
        }
        return true_flight_submit_job(TrueFlightJobType::Status,
                                      false,
                                      std::chrono::milliseconds(800));
    }

    auto true_flight_restore_before_bridge_teardown(std::chrono::milliseconds timeout) -> bool
    {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        true_flight_close_public_admission_and_cancel();
        bool public_jobs_quiescent = true_flight_wait_for_public_jobs_quiescent(
            std::min(timeout, std::chrono::milliseconds(750)));
        if (public_jobs_quiescent &&
            !g_true_flight_enabled.load(std::memory_order_acquire) &&
            !g_true_flight_restoring.load(std::memory_order_acquire) &&
            g_true_flight_restore_confirmed.load(std::memory_order_acquire) &&
            !g_true_flight_restore_unconfirmed.load(std::memory_order_acquire))
        {
            return true;
        }
        (void)true_flight_submit_job(TrueFlightJobType::ShutdownRestore,
                                     false,
                                     std::min(timeout, std::chrono::milliseconds(1000)));
        while (g_true_flight_restoring.load(std::memory_order_acquire) &&
               std::chrono::steady_clock::now() < deadline)
        {
            post_paint_dispatch_message();
            Sleep(10);
        }
        if (!public_jobs_quiescent && std::chrono::steady_clock::now() < deadline)
        {
            public_jobs_quiescent = true_flight_wait_for_public_jobs_quiescent(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    deadline - std::chrono::steady_clock::now()));
        }
        const bool restored = public_jobs_quiescent &&
                              !g_true_flight_enabled.load(std::memory_order_acquire) &&
                              !g_true_flight_restoring.load(std::memory_order_acquire) &&
                              g_true_flight_restore_confirmed.load(std::memory_order_acquire) &&
                              !g_true_flight_restore_unconfirmed.load(std::memory_order_acquire);
        if (!restored)
        {
            (void)true_flight_submit_job(TrueFlightJobType::ForceInactive,
                                         false,
                                         std::chrono::milliseconds(500));
        }
        return restored;
    }
