#include <catch2/catch_test_macros.hpp>

#include <cxxrelay/core.h>

struct PropertyExample
{
   std::string name_;
   int count_{};

   const std::string& getName() const { return name_; }
   void setName(const std::string& name) { name_ = name; }

   int getCount() const { return count_; }
   void setCount(int count) { count_ = count; }

   int getDoubleCount() const { return count_ * 2; }
};

TEST_CASE("Properties support getters and setters", "[reflection][property]")
{
   CxxRelay::TypeRegistry registry;

   registry.type<PropertyExample>("PropertyExample")
      .property("name", &PropertyExample::getName, &PropertyExample::setName)
      .property("count", &PropertyExample::getCount, &PropertyExample::setCount)
      .property("doubleCount", &PropertyExample::getDoubleCount);

   PropertyExample object;
   object.setName("example");
   object.setCount(5);

   SECTION("Serialize through getters")
   {
      auto value = registry.to_value(object);

      CHECK(value.at("name").get<std::string>() == "example");
      CHECK(value.at("doubleCount").as_int64() == 10);
   }
   SECTION("Deserialize through setters")
   {
      auto value = CxxRelay::Value::object({{"name", "updated"}, {"count", std::int64_t{7}}});

      auto restored = registry.from_value<PropertyExample>(value);

      CHECK(restored.getName() == "updated");
      CHECK(restored.getCount() == 7);
      CHECK(restored.getDoubleCount() == 14);
   }
   SECTION("Read-only property is not writable")
   {
      const auto* descriptor = registry.find<PropertyExample>();

      const auto* readonly = descriptor->find_field("doubleCount");

      const auto* writable = descriptor->find_field("name");

      REQUIRE(readonly != nullptr);
      REQUIRE(writable != nullptr);

      CHECK_FALSE(readonly->writable());
      CHECK(writable->writable());
   }
   SECTION("Read-only property is ignored on input")
   {
      auto value = registry.to_value(object);
      value.set("doubleCount", std::int64_t{999});

      auto restored = registry.from_value<PropertyExample>(value);

      CHECK(restored.getCount() == 5);
      CHECK(restored.getDoubleCount() == 10);
   }
}
