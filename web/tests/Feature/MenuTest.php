<?php

namespace Tests\Feature;

use PHPUnit\Framework\Attributes\TestWith;
use Tests\TestCase;

class MenuTest extends TestCase
{
    protected function setUp(): void
    {
        parent::setUp();

        config(['app.key' => 'base64:'.base64_encode(random_bytes(32))]);
    }

    #[TestWith(['/login'])]
    #[TestWith(['/register'])]
    public function test_the_menu_marks_the_page_alone(string $page): void
    {
        $menu = $this->get($page)->assertOk()->getContent();

        $this->assertSame(1, substr_count($menu, 'aria-current="page"'));
        $this->assertMatchesRegularExpression('#href="'.$page.'"\s+aria-current="page"#', $menu);
    }

    #[TestWith(['/login', 'Log in'])]
    #[TestWith(['/register', 'Create an account'])]
    public function test_the_title_starts_with_the_name_of_the_page(string $page, string $name): void
    {
        $this->get($page)->assertOk()->assertSee('<title>'.$name.' | '.config('app.name').'</title>', false);
    }

    public function test_the_page_loads_nothing_from_other_hosts(): void
    {
        $page = $this->get('/login')->assertOk()->getContent();

        $this->assertDoesNotMatchRegularExpression('#(src|<link[^>]*href)="(https?:)?//#', $page);
    }
}
