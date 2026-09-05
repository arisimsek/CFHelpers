function(RUN_AS_ADMIN target_name)
    set_target_properties(${target_name} PROPERTIES LINK_FLAGS "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
endfunction(RUN_AS_ADMIN)

# copy fonts to target output directory
function(COPY_FONTS target_name)
    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/misc/fonts" "$<TARGET_FILE_DIR:${target_name}>/fonts"
        COMMENT "Copying fonts ..."
    )
endfunction(COPY_FONTS)

# copy hid_driver to target output directory
function(COPY_HID_DRIVER target_name)
    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/misc/hid_driver" "$<TARGET_FILE_DIR:${target_name}>/hid_driver"
        COMMENT "Copying virtual input driver ..."
    )
endfunction(COPY_HID_DRIVER)

# copy tesseract_traineddata to target output directory
function(COPY_OCR_TRAINED_DATA target_name)
    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/misc/tesseract_traineddata" "$<TARGET_FILE_DIR:${target_name}>/tesseract_traineddata"
        COMMENT "Copying Tesseract traineddata ..."
    )
endfunction(COPY_OCR_TRAINED_DATA)
