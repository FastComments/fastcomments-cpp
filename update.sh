#!/bin/bash

# FastComments openapi-generator build. The released cpp-restsdk generator silently
# drops operations whose response types it can't model (the entire Moderation API and
# several Public API methods), so cpp must use this build, which also has the nested
# map fix. Just a jar; downloaded on demand.
JAR_BUILD="fastcomments-build-20260630"
JAR_URL="https://github.com/winrid/openapi-generator/releases/download/$JAR_BUILD/openapi-generator-cli.jar"
JAR_FILE="./openapi-generator-cli-$JAR_BUILD.jar"

[ -f "$JAR_FILE" ] || wget -q "$JAR_URL" -O "$JAR_FILE"

# ./templates overrides the generator's own templates to initialize OpenSSL before
# cpprestsdk's thread pool. Templates not present there come from the jar.
rm -rf ./client

if wget -q http://localhost:3001/js/swagger.json -O ./openapi.json; then
    echo "Downloaded OpenAPI spec from running server"
    SPEC_FILE="./openapi.json"
else
    echo "Server not running, using existing OpenAPI spec"
    SPEC_FILE="./openapi.json"
fi

java -jar "$JAR_FILE" generate \
    -i "$SPEC_FILE" \
    -g cpp-restsdk \
    -t ./templates \
    -o ./client \
    -c config.json

echo "Generated C++ client in ./client"

# Generate markdown documentation
echo "Generating markdown documentation..."
rm -rf ./docs
java -jar "$JAR_FILE" generate \
    -i "$SPEC_FILE" \
    -g markdown \
    -o ./docs

if [ $? -eq 0 ]; then
    echo "✓ Generated documentation in ./docs"
else
    echo "✗ Documentation generation failed!"
    exit 1
fi

if [ -d "build" ]; then
    rm -rf build
fi

mkdir build
cd build
cmake ..
make -j8

if [ $? -eq 0 ]; then
    echo "✓ C++ SDK built successfully!"
else
    echo "✗ Build failed!"
    exit 1
fi
