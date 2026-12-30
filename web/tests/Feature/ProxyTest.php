<?php

namespace Tests\Feature;

use PHPUnit\Framework\Attributes\TestWith;
use Tests\TestCase;

class ProxyTest extends TestCase
{
    protected function setUp(): void
    {
        parent::setUp();

        config(['app.key' => 'base64:'.base64_encode(random_bytes(32))]);
    }

    #[TestWith(['172.18.0.5', '203.0.113.9', true])]
    #[TestWith(['198.51.100.7', '198.51.100.7', false])]
    public function test_a_visitor_has_the_address_that_a_proxy_nearby_tells(string $from, string $ip, bool $secure): void
    {
        $this->withServerVariables(['REMOTE_ADDR' => $from])
            ->withHeaders(['X-Forwarded-For' => '203.0.113.9', 'X-Forwarded-Proto' => 'https'])
            ->get('/register')
            ->assertOk();

        $this->assertSame($ip, request()->ip());
        $this->assertSame($secure, request()->isSecure());
    }

    public function test_the_play_link_needs_an_address(): void
    {
        $this->get('/register')->assertDontSee('>Play<', false);

        config(['nanommo.play_url' => '/play/']);

        $this->get('/register')->assertSee('<a href="/play/">Play</a>', false);
    }
}
