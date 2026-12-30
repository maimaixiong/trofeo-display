pluginManagement {
    repositories {
        // Domestic mirrors only. In this environment java can reach Aliyun but
        // NOT international hosts (Google / Maven Central / Gradle Plugin
        // Portal), so keeping those as fallbacks just stalls on connect
        // timeouts. Aliyun mirrors all three.
        maven("https://maven.aliyun.com/repository/gradle-plugin")
        maven("https://maven.aliyun.com/repository/google")
        maven("https://maven.aliyun.com/repository/public")
    }
}

dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        maven("https://maven.aliyun.com/repository/google")
        maven("https://maven.aliyun.com/repository/public")
    }
}

rootProject.name = "myOBD"
include(":app")
