cmake_minimum_required(VERSION 3.20)
project(bitcoin_faucet VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenSSL REQUIRED COMPONENTS Crypto SSL)
find_package(Threads REQUIRED)

add_library(btcF_core
    src/supply.c
    src/device.c
    src/device_entitlement.c
    src/amount.c
    src/block.c
    src/block_v1.c
    src/merkle.c
    src/crypto.c
    src/post_quantum.c
    src/transaction.c
    src/utxo.c
    src/wallet_keys.c
    src/wallet_hybrid.c
    src/wallet.c
    src/p2p.c
    src/p2p_handshake.c
    src/p2p_inventory.c
    src/p2p_messages.c
    src/p2p_headers.c
    src/p2p_requests.c
    src/p2p_peers.c
    src/p2p_session.c
    src/eligibility.c
    src/proposer.c
    src/bft.c
    src/bft_hybrid.c
    src/pof_participation.c
    src/btcn_participation_event_v2.c
    src/btcn_pon_event_v1.c
    src/btcn_p2p_sync_v2.c
    src/btcn_peer_discovery_v1.c
    src/btcn_node_identity_v1.c
    src/btcn_peer_book_v1.c
    src/btcn_block_transfer_v1.c
    src/btcn_block_store_v1.c
    src/btcn_bft_commit.c
    src/btcn_bft_state_v1.c
    src/btcn_header_store.c
)
target_include_directories(btcF_core PUBLIC include)
target_link_libraries(btcF_core PUBLIC OpenSSL::Crypto)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()

add_executable(btcF_supply_tests tests/test_supply.c)
target_link_libraries(btcF_supply_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_supply_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME supply_invariants COMMAND btcF_supply_tests)

add_executable(btcF_device_tests tests/test_device.c)
target_link_libraries(btcF_device_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_device_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME device_weight_invariants COMMAND btcF_device_tests)

add_executable(btcF_device_entitlement_tests tests/test_device_entitlement.c)
target_link_libraries(btcF_device_entitlement_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_device_entitlement_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME signed_device_entitlement COMMAND btcF_device_entitlement_tests)

add_executable(btcF_amount_tests tests/test_amount.c)
target_link_libraries(btcF_amount_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_amount_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME amount_invariants COMMAND btcF_amount_tests)

add_executable(btcF_block_tests tests/test_block.c)
target_link_libraries(btcF_block_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_block_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME block_header_invariants COMMAND btcF_block_tests)

add_executable(btcF_block_v1_tests tests/test_block_v1.c)
target_link_libraries(btcF_block_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_block_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME full_block_v1_envelope COMMAND btcF_block_v1_tests)

add_executable(btcn_block_store_v1_tests tests/test_btcn_block_store_v1.c)
target_link_libraries(btcn_block_store_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_block_store_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
add_test(NAME btcn_block_store_v1_persistence COMMAND btcn_block_store_v1_tests)

add_executable(btcn_block_transfer_v1_tests tests/test_btcn_block_transfer_v1.c)
target_link_libraries(btcn_block_transfer_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_block_transfer_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_block_transfer_v1 COMMAND btcn_block_transfer_v1_tests)


add_executable(btcF_merkle_tests tests/test_merkle.c)
target_link_libraries(btcF_merkle_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_merkle_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME merkle_tree_invariants COMMAND btcF_merkle_tests)

add_executable(btcF_post_quantum_tests tests/test_post_quantum.c)
target_link_libraries(btcF_post_quantum_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_post_quantum_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME post_quantum_ml_dsa_65 COMMAND btcF_post_quantum_tests)

add_executable(btcF_crypto_tests tests/test_crypto.c)
target_link_libraries(btcF_crypto_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_crypto_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME ed25519_crypto_invariants COMMAND btcF_crypto_tests)

add_executable(btcF_utxo_tests tests/test_utxo.c)
target_link_libraries(btcF_utxo_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_utxo_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_ledger_invariants COMMAND btcF_utxo_tests)

add_executable(btcF_utxo_apply_tests tests/test_utxo_apply.c)
target_link_libraries(btcF_utxo_apply_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_utxo_apply_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_transaction_application COMMAND btcF_utxo_apply_tests)

add_executable(btcF_utxo_block_apply_tests tests/test_utxo_block_apply.c)
target_link_libraries(btcF_utxo_block_apply_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_utxo_block_apply_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_atomic_block_application COMMAND btcF_utxo_block_apply_tests)

add_executable(btcF_utxo_snapshot_tests tests/test_utxo_snapshot.c)
target_link_libraries(btcF_utxo_snapshot_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_utxo_snapshot_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_snapshot_persistence COMMAND btcF_utxo_snapshot_tests)

add_executable(btcF_transaction_tests tests/test_transaction.c)
target_link_libraries(btcF_transaction_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_transaction_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME transaction_serialization_invariants COMMAND btcF_transaction_tests)

add_executable(btcF_wallet_keys_tests tests/test_wallet_keys.c)
target_link_libraries(btcF_wallet_keys_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_wallet_keys_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_wif_invariants COMMAND btcF_wallet_keys_tests)

add_executable(btcF_wallet_hybrid_tests tests/test_wallet_hybrid.c)
target_link_libraries(btcF_wallet_hybrid_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_wallet_hybrid_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_hybrid_signature_invariants COMMAND btcF_wallet_hybrid_tests)

add_executable(btcF_p2p_tests tests/test_p2p.c)
target_link_libraries(btcF_p2p_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_frame_invariants COMMAND btcF_p2p_tests)

add_executable(btcF_p2p_handshake_tests tests/test_p2p_handshake.c)
target_link_libraries(btcF_p2p_handshake_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_handshake_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_version_handshake COMMAND btcF_p2p_handshake_tests)

add_executable(btcF_p2p_inventory_tests tests/test_p2p_inventory.c)
target_link_libraries(btcF_p2p_inventory_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_inventory_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_inventory_codec COMMAND btcF_p2p_inventory_tests)

add_executable(btcF_p2p_messages_tests tests/test_p2p_messages.c)
target_link_libraries(btcF_p2p_messages_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_messages_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_inventory_messages COMMAND btcF_p2p_messages_tests)

add_executable(btcF_p2p_headers_tests tests/test_p2p_headers.c)
target_link_libraries(btcF_p2p_headers_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_headers_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_block_header_sync COMMAND btcF_p2p_headers_tests)

add_executable(btcF_p2p_requests_tests tests/test_p2p_requests.c)
target_link_libraries(btcF_p2p_requests_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_requests_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_request_tracking COMMAND btcF_p2p_requests_tests)

add_executable(btcF_eligibility_tests tests/test_eligibility.c)
target_link_libraries(btcF_eligibility_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_eligibility_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME eligibility_replay_invariants COMMAND btcF_eligibility_tests)
 
add_executable(btcF_proposer_tests tests/test_proposer.c)
target_link_libraries(btcF_proposer_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_proposer_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME proposer_selection_invariants COMMAND btcF_proposer_tests)

add_executable(btcF_bft_tests tests/test_bft.c)
target_link_libraries(btcF_bft_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_bft_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME bft_vote_certificate_invariants COMMAND btcF_bft_tests)

add_executable(btcF_bft_hybrid_tests tests/test_bft_hybrid.c)
target_link_libraries(btcF_bft_hybrid_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_bft_hybrid_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME bft_hybrid_v2_invariants COMMAND btcF_bft_hybrid_tests)

add_executable(btcF_pof_participation_tests tests/test_pof_participation.c)
target_link_libraries(btcF_pof_participation_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_pof_participation_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME pof_participation_replay_invariants COMMAND btcF_pof_participation_tests)

add_executable(btcF_wallet_cli apps/wallet-cli/main.c)
target_link_libraries(btcF_wallet_cli PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_wallet_cli PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(btcF_wallet_tests tests/test_wallet.c)
target_link_libraries(btcF_wallet_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_wallet_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_file_workflow COMMAND btcF_wallet_tests)

add_executable(btcF_p2p_peers_tests tests/test_p2p_peers.c)
target_link_libraries(btcF_p2p_peers_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_peers_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_peer_registry COMMAND btcF_p2p_peers_tests)

add_executable(btcF_p2p_session_tests tests/test_p2p_session.c)
target_link_libraries(btcF_p2p_session_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcF_p2p_session_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_session_lifecycle COMMAND btcF_p2p_session_tests)

add_executable(btcn_protocol_identity_v2_tests tests/test_btcn_protocol_identity_v2.c)
target_include_directories(btcn_protocol_identity_v2_tests PRIVATE include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_protocol_identity_v2_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_protocol_identity_v2 COMMAND btcn_protocol_identity_v2_tests)

add_executable(btcn_p2p_sync_v2_tests tests/test_btcn_p2p_sync_v2.c)
target_link_libraries(btcn_p2p_sync_v2_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_p2p_sync_v2_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_p2p_getheaders_v2_codec COMMAND btcn_p2p_sync_v2_tests)

add_executable(btcn_testnet_v1_tests tests/test_btcn_testnet_v1.c)
target_link_libraries(btcn_testnet_v1_tests PRIVATE btcF_core OpenSSL::Crypto)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_testnet_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_testnet_v1_identity COMMAND btcn_testnet_v1_tests)

add_executable(btcn_node_identity_v1_tests tests/test_btcn_node_identity_v1.c)
target_link_libraries(btcn_node_identity_v1_tests PRIVATE btcF_core OpenSSL::Crypto)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_node_identity_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
add_test(NAME btcn_node_identity_v1_endpoint_independent COMMAND btcn_node_identity_v1_tests)

add_executable(btcn_peer_discovery_v1_tests tests/test_btcn_peer_discovery_v1.c)
target_link_libraries(btcn_peer_discovery_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_peer_discovery_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_peer_discovery_v1_codec COMMAND btcn_peer_discovery_v1_tests)

add_executable(btcn_participation_event_v2_tests tests/test_btcn_participation_event_v2.c)
target_link_libraries(btcn_participation_event_v2_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_participation_event_v2_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_v2_participation_event_commitment COMMAND btcn_participation_event_v2_tests)


add_executable(btcn_node apps/node/main.c)
target_link_libraries(btcn_node PRIVATE btcF_core OpenSSL::SSL Threads::Threads)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_node PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# Standalone server distribution target built from the BTCN core node engine.
add_executable(btcn_network_server apps/node/main.c)
target_link_libraries(btcn_network_server PRIVATE btcF_core OpenSSL::SSL Threads::Threads)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_network_server PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(btcn_header_store_fixture tests/btcn_header_store_fixture.c)
target_link_libraries(btcn_header_store_fixture PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_header_store_fixture PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()


add_executable(btcn_block_sync_fixture tests/btcn_block_sync_fixture.c)
target_link_libraries(btcn_block_sync_fixture PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_block_sync_fixture PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()

add_test(
    NAME btcn_p2p_header_sync_integration
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_btcn_three_node_transport.sh
        $<TARGET_FILE:btcn_node> $<TARGET_FILE:btcn_header_store_fixture>
)
set_tests_properties(btcn_p2p_header_sync_integration PROPERTIES TIMEOUT 45)


add_executable(btcn_bft_commit_tests tests/test_btcn_bft_commit.c)
target_link_libraries(btcn_bft_commit_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_bft_commit_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME btcn_bft_commit_gate COMMAND btcn_bft_commit_tests)
# Keep the commit-gate and three-node TLS smoke tests in the strict-C11 CI matrix.

add_executable(btcn_header_store_tests tests/test_btcn_header_store.c)
target_link_libraries(btcn_header_store_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_header_store_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# Release configurations define NDEBUG, which disables assert-based test checks.
# Explicitly re-enable assertions for every test executable so CI tests execute
# their checks in Release and sanitizer configurations.
get_property(BTCN_ALL_TARGETS DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(BTCN_TARGET IN LISTS BTCN_ALL_TARGETS)
    if(BTCN_TARGET MATCHES "_tests$")
        target_compile_options(${BTCN_TARGET} PRIVATE -UNDEBUG)
    endif()
endforeach()
add_test(NAME btcn_header_store_persistence COMMAND btcn_header_store_tests)

target_link_libraries(btcn_peer_discovery_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_peer_discovery_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()


add_executable(btcn_peer_book_v1_tests tests/test_btcn_peer_book_v1.c)
target_link_libraries(btcn_peer_book_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_peer_book_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
add_test(NAME btcn_peer_book_v1_persistence COMMAND btcn_peer_book_v1_tests)

add_executable(btcn_pon_event_v1_tests tests/test_btcn_pon_event_v1.c)
target_link_libraries(btcn_pon_event_v1_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_pon_event_v1_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
add_test(NAME btcn_pon_event_v1_signature_and_epoch COMMAND btcn_pon_event_v1_tests)

add_executable(btcn_bft_round_lock_tests tests/test_btcn_bft_state_v1.c)
target_link_libraries(btcn_bft_round_lock_tests PRIVATE btcF_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(btcn_bft_round_lock_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)
endif()
add_test(NAME btcn_bft_state_v1_round_lock_finality COMMAND btcn_bft_round_lock_tests)

add_test(NAME btcn_localhost_rpc_security COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_btcn_localhost_rpc.sh $<TARGET_FILE:btcn_node>)
set_tests_properties(btcn_localhost_rpc_security PROPERTIES TIMEOUT 30)
