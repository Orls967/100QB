# frozen_string_literal: true

require 'minitest/autorun'
require 'eranos_credibility'

class TestSelftest < Minitest::Test
  def test_selftest
    res = EranosCredibility::Selftest.run_all
    assert res[:anchors][:a1][:pass]
    assert res[:anchors][:a2][:pass]
    assert res[:anchors][:a3][:pass]
    assert res[:anchors][:a4][:pass]
    assert res[:anchors][:a5][:pass]
    assert res[:anchors][:a6][:pass]
    assert res[:anchors][:a7][:pass]
    refute_empty res[:parity_checksum]
  end
end
