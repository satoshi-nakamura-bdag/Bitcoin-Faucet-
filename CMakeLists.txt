cmake_minimum_required(VERSION 3.20)
project(bitcoin_network VERSION 0.2.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_library(btcn_core
    src/supply.c
    src/device.c
    src/device_entitlement.c
    src/amount.c
    src/block.c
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
    src/ponp_participation.c
)
target_include_directories(btcn_core PUBLIC include)
target_link_libraries(bnet_core PUBLIC OpenSSL::Crypto)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()

add_executable(bnet_supply_tests tests/test_supply.c)
target_link_libraries(bnet_supply_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_supply_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME supply_invariants COMMAND bnet_supply_tests)

add_executable(bnet_device_tests tests/test_device.c)
target_link_libraries(bnet_device_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_device_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME device_weight_invariants COMMAND bnet_device_tests)

add_executable(bnet_device_entitlement_tests tests/test_device_entitlement.c)
target_link_libraries(bnet_device_entitlement_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_device_entitlement_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME signed_device_entitlement COMMAND bnet_device_entitlement_tests)

add_executable(bnet_amount_tests tests/test_amount.c)
target_link_libraries(bnet_amount_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_amount_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME amount_invariants COMMAND bnet_amount_tests)

add_executable(bnet_block_tests tests/test_block.c)
target_link_libraries(bnet_block_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_block_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME block_header_invariants COMMAND bnet_block_tests)

add_executable(bnet_merkle_tests tests/test_merkle.c)
target_link_libraries(bnet_merkle_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_merkle_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME merkle_tree_invariants COMMAND bnet_merkle_tests)

add_executable(bnet_post_quantum_tests tests/test_post_quantum.c)
target_link_libraries(bnet_post_quantum_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_post_quantum_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME post_quantum_ml_dsa_65 COMMAND bnet_post_quantum_tests)

add_executable(bnet_crypto_tests tests/test_crypto.c)
target_link_libraries(bnet_crypto_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_crypto_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME ed25519_crypto_invariants COMMAND bnet_crypto_tests)

add_executable(bnet_utxo_tests tests/test_utxo.c)
target_link_libraries(bnet_utxo_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_utxo_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_ledger_invariants COMMAND bnet_utxo_tests)

add_executable(bnet_utxo_apply_tests tests/test_utxo_apply.c)
target_link_libraries(bnet_utxo_apply_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_utxo_apply_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_transaction_application COMMAND bnet_utxo_apply_tests)

add_executable(bnet_utxo_snapshot_tests tests/test_utxo_snapshot.c)
target_link_libraries(bnet_utxo_snapshot_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_utxo_snapshot_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME utxo_snapshot_persistence COMMAND bnet_utxo_snapshot_tests)

add_executable(bnet_transaction_tests tests/test_transaction.c)
target_link_libraries(bnet_transaction_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_transaction_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME transaction_serialization_invariants COMMAND bnet_transaction_tests)

add_executable(bnet_wallet_keys_tests tests/test_wallet_keys.c)
target_link_libraries(bnet_wallet_keys_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_wallet_keys_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_wif_invariants COMMAND bnet_wallet_keys_tests)

add_executable(bnet_wallet_hybrid_tests tests/test_wallet_hybrid.c)
target_link_libraries(bnet_wallet_hybrid_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_wallet_hybrid_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_hybrid_signature_invariants COMMAND bnet_wallet_hybrid_tests)

add_executable(bnet_p2p_tests tests/test_p2p.c)
target_link_libraries(bnet_p2p_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_frame_invariants COMMAND bnet_p2p_tests)

add_executable(bnet_p2p_handshake_tests tests/test_p2p_handshake.c)
target_link_libraries(bnet_p2p_handshake_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_handshake_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_version_handshake COMMAND bnet_p2p_handshake_tests)

add_executable(bnet_p2p_inventory_tests tests/test_p2p_inventory.c)
target_link_libraries(bnet_p2p_inventory_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_inventory_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_inventory_codec COMMAND bnet_p2p_inventory_tests)

add_executable(bnet_p2p_messages_tests tests/test_p2p_messages.c)
target_link_libraries(bnet_p2p_messages_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_messages_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_inventory_messages COMMAND bnet_p2p_messages_tests)

add_executable(bnet_p2p_headers_tests tests/test_p2p_headers.c)
target_link_libraries(bnet_p2p_headers_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_headers_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_block_header_sync COMMAND bnet_p2p_headers_tests)

add_executable(bnet_p2p_requests_tests tests/test_p2p_requests.c)
target_link_libraries(bnet_p2p_requests_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_requests_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_request_tracking COMMAND bnet_p2p_requests_tests)

add_executable(bnet_eligibility_tests tests/test_eligibility.c)
target_link_libraries(bnet_eligibility_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_eligibility_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME eligibility_replay_invariants COMMAND bnet_eligibility_tests)
 
add_executable(bnet_proposer_tests tests/test_proposer.c)
target_link_libraries(bnet_proposer_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_proposer_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME proposer_selection_invariants COMMAND bnet_proposer_tests)

add_executable(bnet_bft_tests tests/test_bft.c)
target_link_libraries(bnet_bft_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_bft_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME bft_vote_certificate_invariants COMMAND bnet_bft_tests)

add_executable(bnet_bft_hybrid_tests tests/test_bft_hybrid.c)
target_link_libraries(bnet_bft_hybrid_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_bft_hybrid_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME bft_hybrid_v2_invariants COMMAND bnet_bft_hybrid_tests)

add_executable(bnet_ponp_participation_tests tests/test_ponp_participation.c)
target_link_libraries(bnet_ponp_participation_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_ponp_participation_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME ponp_participation_replay_invariants COMMAND bnet_ponp_participation_tests)

add_executable(bnet_wallet_cli apps/wallet-cli/main.c)
target_link_libraries(bnet_wallet_cli PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_wallet_cli PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(bnet_wallet_tests tests/test_wallet.c)
target_link_libraries(bnet_wallet_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_wallet_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME wallet_file_workflow COMMAND bnet_wallet_tests)

add_executable(bnet_p2p_peers_tests tests/test_p2p_peers.c)
target_link_libraries(bnet_p2p_peers_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_peers_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_peer_registry COMMAND bnet_p2p_peers_tests)

add_executable(bnet_p2p_session_tests tests/test_p2p_session.c)
target_link_libraries(bnet_p2p_session_tests PRIVATE bnet_core)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bnet_p2p_session_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME p2p_session_lifecycle COMMAND bnet_p2p_session_tests)
