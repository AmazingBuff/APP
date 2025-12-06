function(add_sample sample_name)
    add_executable(${sample_name})
    target_sources(${sample_name} PRIVATE ${sample_name}.cpp)
    target_link_libraries(${sample_name} PUBLIC ${PROJECT_NAME})
endfunction()

function(add_samples sample_list)
    foreach (sample ${sample_list})
        add_sample(${sample})
    endforeach ()
endfunction()

add_samples(
    point
)