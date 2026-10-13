find_package(Python REQUIRED COMPONENTS Interpreter)

if(Python_Interpreter_FOUND)
  # distutils was removed in Python 3.12; FindPython provides the same path
  set(PYTHON_PACKAGES_DIR "${Python_SITELIB}")

  install(FILES
    molequeue/__init__.py
    molequeue/client.py
    molequeue/utils.py
    DESTINATION "${PYTHON_PACKAGES_DIR}/molequeue")
endif()
