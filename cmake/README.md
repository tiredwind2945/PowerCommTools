# CMake 模块

只有出现跨功能复用的构建职责时才在此增加 `.cmake` 文件。主目标保持在
`src/CMakeLists.txt`；已同时被应用和测试消费的功能源码，可由功能目录内的
`sources.cmake` 维护唯一清单，避免两处手工同步。
